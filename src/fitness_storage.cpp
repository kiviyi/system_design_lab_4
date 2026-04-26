#include "fitness_storage.hpp"

#include <algorithm>
#include <utility>

#include <userver/components/component.hpp>
#include <userver/formats/bson/document.hpp>
#include <userver/formats/bson/inline.hpp>
#include <userver/formats/bson/value.hpp>
#include <userver/formats/common/type.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <userver/server/http/http_status.hpp>
#include <userver/storages/mongo/component.hpp>
#include <userver/storages/mongo/exception.hpp>
#include <userver/storages/mongo/options.hpp>
#include <userver/utils/uuid4.hpp>

#include "api_utils.hpp"

USERVER_NAMESPACE_BEGIN

namespace fitness_tracker {

namespace {

using formats::bson::MakeDoc;
using formats::bson::MakeArray;
namespace mongo_options = storages::mongo::options;

constexpr std::string_view kUsersCollection = "users";
constexpr std::string_view kExercisesCollection = "exercises";
constexpr std::string_view kWorkoutsCollection = "workouts";

}  // namespace

FitnessStorage::FitnessStorage(const components::ComponentConfig& config, const components::ComponentContext& context)
    : LoggableComponentBase(config, context),
      mongo_pool_(context.FindComponent<components::Mongo>("mongo-db").GetPool()) {}

User FitnessStorage::CreateUser(
    const std::string& username,
    const std::string& first_name,
    const std::string& last_name,
    const std::string& email,
    const std::string& password
) {
  ValidateUser(username, first_name, last_name, email, password);

  if (Users().FindOne(MakeDoc("username", username))) {
    throw ApiException(server::http::HttpStatus::kConflict, "Username already exists");
  }
  if (Users().FindOne(MakeDoc("email", email))) {
    throw ApiException(server::http::HttpStatus::kConflict, "Email already exists");
  }

  User user{
      .id = utils::generators::GenerateUuid(),
      .username = username,
      .first_name = first_name,
      .last_name = last_name,
      .email = email,
      .hashed_password = HashPassword(password),
  };

  Users().InsertOne(MakeDoc(
      "_id", user.id,
      "username", user.username,
      "first_name", user.first_name,
      "last_name", user.last_name,
      "email", user.email,
      "hashed_password", user.hashed_password
  ));

  return user;
}

std::string FitnessStorage::Login(const std::string& username, const std::string& password) {
  const auto user = FindUserByUsername(username);
  if (!user || user->hashed_password != HashPassword(password)) {
    throw ApiException(server::http::HttpStatus::kUnauthorized, "Incorrect username or password");
  }

  const auto token = utils::generators::GenerateUuid();
  active_tokens_[token] = user->username;
  return token;
}

std::string FitnessStorage::Authorize(const server::http::HttpRequest& request) const {
  const auto header = request.GetHeader("Authorization");
  if (!header.starts_with(kBearerPrefix)) {
    throw ApiException(server::http::HttpStatus::kUnauthorized, "Could not validate credentials");
  }

  const auto token = std::string{header.substr(kBearerPrefix.size())};
  const auto token_it = active_tokens_.find(token);
  if (token_it == active_tokens_.end()) {
    throw ApiException(server::http::HttpStatus::kUnauthorized, "Could not validate credentials");
  }
  return token_it->second;
}

std::vector<User> FitnessStorage::SearchUsers(
    const std::optional<std::string>& username,
    const std::optional<std::string>& first_name,
    const std::optional<std::string>& last_name
) const {
  if (!username && !first_name && !last_name) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Provide at least one search parameter");
  }

  std::vector<User> users;
  if (username) {
    const auto user = FindUserByUsername(*username);
    if (user) users.push_back(*user);
    return users;
  }

  for (const auto& doc : Users().Find({})) {
    const auto user = ParseUserDoc(doc);
    const bool first_ok = !first_name || WildcardMatch(*first_name, user.first_name);
    const bool last_ok = !last_name || WildcardMatch(*last_name, user.last_name);
    if (first_ok && last_ok) {
      users.push_back(user);
    }
  }

  std::sort(users.begin(), users.end(), [](const auto& lhs, const auto& rhs) {
    return lhs.username < rhs.username;
  });
  return users;
}

Exercise FitnessStorage::CreateExercise(const std::string& name, const std::string& description, const std::string& muscle_group) {
  if (name.empty() || name.size() > 200) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Exercise name must be between 1 and 200 characters");
  }
  if (description.size() > 1000) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Exercise description cannot exceed 1000 characters");
  }
  if (muscle_group.empty() || muscle_group.size() > 100) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Muscle group must be between 1 and 100 characters");
  }

  Exercise exercise{
      .id = utils::generators::GenerateUuid(),
      .name = name,
      .description = description,
      .muscle_group = muscle_group,
  };

  Exercises().InsertOne(MakeDoc(
      "_id", exercise.id,
      "name", exercise.name,
      "description", exercise.description,
      "muscle_group", exercise.muscle_group
  ));
  return exercise;
}

std::vector<Exercise> FitnessStorage::GetExercises() const {
  std::vector<Exercise> exercises;
  for (const auto& doc : Exercises().Find({}, mongo_options::Sort{{{"name", mongo_options::Sort::kAscending}}})) {
    exercises.push_back(ParseExerciseDoc(doc));
  }
  return exercises;
}

Workout FitnessStorage::CreateWorkout(
    const std::string& user_id,
    const std::string& name,
    const std::optional<std::string>& date
) {
  if (name.empty() || name.size() > 200) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Workout name must be between 1 and 200 characters");
  }
  if (date && !IsValidDate(*date)) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Date must be in YYYY-MM-DD format");
  }

  EnsureUserExists(user_id);

  Workout workout{
      .id = utils::generators::GenerateUuid(),
      .user_id = user_id,
      .name = name,
      .date = date.value_or(CurrentDateIso()),
      .exercises = {},
  };

  Workouts().InsertOne(MakeDoc(
      "_id", workout.id,
      "user_id", workout.user_id,
      "name", workout.name,
      "date", workout.date,
      "exercises", MakeArray(),
      "created_at", CurrentTimestampIso()
  ));

  return workout;
}

Workout FitnessStorage::AddExerciseToWorkout(
    const std::string& user_id,
    const std::string& workout_id,
    const std::string& exercise_id,
    int sets,
    int reps,
    double weight
) {
  if (sets < 1 || sets > 100) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Sets must be between 1 and 100");
  }
  if (reps < 1 || reps > 1000) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Reps must be between 1 and 1000");
  }
  if (weight < 0) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Weight cannot be negative");
  }

  EnsureUserExists(user_id);

  const auto workout = FindWorkoutById(workout_id);
  if (!workout) {
    throw ApiException(server::http::HttpStatus::kNotFound, "Workout not found");
  }
  if (workout->user_id != user_id) {
    throw ApiException(server::http::HttpStatus::kForbidden, "Workout does not belong to this user");
  }

  const auto exercise = FindExerciseById(exercise_id);
  if (!exercise) {
    throw ApiException(server::http::HttpStatus::kNotFound, "Exercise not found");
  }

  Workouts().UpdateOne(
      MakeDoc("_id", workout_id),
      MakeDoc(
          "$push",
          MakeDoc(
              "exercises",
              MakeDoc(
                  "exercise_id", exercise_id,
                  "exercise_name", exercise->name,
                  "sets", sets,
                  "reps", reps,
                  "weight", weight
              )
          )
      )
  );

  return *FindWorkoutById(workout_id);
}

std::vector<Workout> FitnessStorage::GetUserWorkouts(const std::string& user_id) const {
  EnsureUserExists(user_id);

  std::vector<Workout> workouts;
  for (const auto& doc : Workouts().Find(
           MakeDoc("user_id", user_id),
           mongo_options::Sort{{{"date", mongo_options::Sort::kDescending}}})) {
    workouts.push_back(ParseWorkoutDoc(doc));
  }
  return workouts;
}

formats::json::Value FitnessStorage::GetWorkoutStats(
    const std::string& user_id,
    const std::string& start_date,
    const std::string& end_date
) const {
  if (!IsValidDate(start_date) || !IsValidDate(end_date)) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Date must be in YYYY-MM-DD format");
  }

  EnsureUserExists(user_id);

  std::vector<Workout> workouts;
  for (const auto& doc : Workouts().Find(
           MakeDoc(
               "user_id", user_id,
               "date", MakeDoc("$gte", start_date, "$lte", end_date)
           ))) {
    workouts.push_back(ParseWorkoutDoc(doc));
  }

  std::sort(workouts.begin(), workouts.end(), [](const auto& lhs, const auto& rhs) {
    if (lhs.date != rhs.date) return lhs.date < rhs.date;
    return lhs.name < rhs.name;
  });

  int total_exercises = 0;
  int total_sets = 0;
  int total_reps = 0;
  int total_workouts = 0;
  formats::json::ValueBuilder workouts_builder(formats::common::Type::kArray);

  for (const auto& workout : workouts) {
    ++total_workouts;
    workouts_builder.PushBack(WorkoutToJson(workout));
    total_exercises += static_cast<int>(workout.exercises.size());
    for (const auto& exercise : workout.exercises) {
      total_sets += exercise.sets;
      total_reps += exercise.sets * exercise.reps;
    }
  }

  formats::json::ValueBuilder builder(formats::common::Type::kObject);
  builder["user_id"] = user_id;
  builder["start_date"] = start_date;
  builder["end_date"] = end_date;
  builder["total_workouts"] = total_workouts;
  builder["total_exercises"] = total_exercises;
  builder["total_sets"] = total_sets;
  builder["total_reps"] = total_reps;
  builder["workouts"] = workouts_builder.ExtractValue();
  return builder.ExtractValue();
}

formats::json::Value FitnessStorage::UserToJson(const User& user) const {
  formats::json::ValueBuilder builder(formats::common::Type::kObject);
  builder["id"] = user.id;
  builder["username"] = user.username;
  builder["first_name"] = user.first_name;
  builder["last_name"] = user.last_name;
  builder["email"] = user.email;
  return builder.ExtractValue();
}

formats::json::Value FitnessStorage::ExerciseToJson(const Exercise& exercise) const {
  formats::json::ValueBuilder builder(formats::common::Type::kObject);
  builder["id"] = exercise.id;
  builder["name"] = exercise.name;
  builder["description"] = exercise.description;
  builder["muscle_group"] = exercise.muscle_group;
  return builder.ExtractValue();
}

formats::json::Value FitnessStorage::WorkoutToJson(const Workout& workout) const {
  formats::json::ValueBuilder builder(formats::common::Type::kObject);
  builder["id"] = workout.id;
  builder["user_id"] = workout.user_id;
  builder["name"] = workout.name;
  builder["date"] = workout.date;

  formats::json::ValueBuilder exercises_builder(formats::common::Type::kArray);
  for (const auto& exercise : workout.exercises) {
    formats::json::ValueBuilder exercise_builder(formats::common::Type::kObject);
    exercise_builder["exercise_id"] = exercise.exercise_id;
    exercise_builder["exercise_name"] = exercise.exercise_name;
    exercise_builder["sets"] = exercise.sets;
    exercise_builder["reps"] = exercise.reps;
    exercise_builder["weight"] = exercise.weight;
    exercises_builder.PushBack(exercise_builder.ExtractValue());
  }

  builder["exercises"] = exercises_builder.ExtractValue();
  return builder.ExtractValue();
}

void FitnessStorage::ValidateUser(
    const std::string& username,
    const std::string& first_name,
    const std::string& last_name,
    const std::string& email,
    const std::string& password
) const {
  if (username.size() < 3 || username.size() > 50) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Username must be between 3 and 50 characters");
  }
  if (first_name.empty() || first_name.size() > 100) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "First name must be between 1 and 100 characters");
  }
  if (last_name.empty() || last_name.size() > 100) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Last name must be between 1 and 100 characters");
  }
  if (!IsValidEmail(email)) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Invalid email");
  }
  if (password.size() < 6) {
    throw ApiException(server::http::HttpStatus::kBadRequest, "Password must be at least 6 characters");
  }
}

void FitnessStorage::EnsureUserExists(const std::string& user_id) const {
  if (!Users().FindOne(MakeDoc("_id", user_id))) {
    throw ApiException(server::http::HttpStatus::kNotFound, "User not found");
  }
}

User FitnessStorage::GetUserById(const std::string& user_id) const {
  const auto doc = Users().FindOne(MakeDoc("_id", user_id));
  if (!doc) {
    throw ApiException(server::http::HttpStatus::kNotFound, "User not found");
  }
  return ParseUserDoc(*doc);
}

std::optional<User> FitnessStorage::FindUserByUsername(const std::string& username) const {
  const auto doc = Users().FindOne(MakeDoc("username", username));
  if (!doc) return std::nullopt;
  return ParseUserDoc(*doc);
}

std::optional<Exercise> FitnessStorage::FindExerciseById(const std::string& exercise_id) const {
  const auto doc = Exercises().FindOne(MakeDoc("_id", exercise_id));
  if (!doc) return std::nullopt;
  return ParseExerciseDoc(*doc);
}

std::optional<Workout> FitnessStorage::FindWorkoutById(const std::string& workout_id) const {
  const auto doc = Workouts().FindOne(MakeDoc("_id", workout_id));
  if (!doc) return std::nullopt;
  return ParseWorkoutDoc(*doc);
}

User FitnessStorage::ParseUserDoc(const formats::bson::Document& doc) const {
  return User{
      .id = doc["_id"].As<std::string>(),
      .username = doc["username"].As<std::string>(),
      .first_name = doc["first_name"].As<std::string>(),
      .last_name = doc["last_name"].As<std::string>(),
      .email = doc["email"].As<std::string>(),
      .hashed_password = doc["hashed_password"].As<std::string>(),
  };
}

Exercise FitnessStorage::ParseExerciseDoc(const formats::bson::Document& doc) const {
  return Exercise{
      .id = doc["_id"].As<std::string>(),
      .name = doc["name"].As<std::string>(),
      .description = doc["description"].As<std::string>(),
      .muscle_group = doc["muscle_group"].As<std::string>(),
  };
}

Workout FitnessStorage::ParseWorkoutDoc(const formats::bson::Document& doc) const {
  Workout workout{
      .id = doc["_id"].As<std::string>(),
      .user_id = doc["user_id"].As<std::string>(),
      .name = doc["name"].As<std::string>(),
      .date = doc["date"].As<std::string>(),
      .exercises = {},
  };

  if (doc["exercises"].IsArray()) {
    for (const auto& item : doc["exercises"]) {
      workout.exercises.push_back(WorkoutExercise{
          .exercise_id = item["exercise_id"].As<std::string>(),
          .exercise_name = item["exercise_name"].As<std::string>(),
          .sets = item["sets"].As<int>(),
          .reps = item["reps"].As<int>(),
          .weight = item["weight"].As<double>(),
      });
    }
  }

  return workout;
}

storages::mongo::Collection FitnessStorage::Users() const {
  return mongo_pool_->GetCollection(std::string{kUsersCollection});
}

storages::mongo::Collection FitnessStorage::Exercises() const {
  return mongo_pool_->GetCollection(std::string{kExercisesCollection});
}

storages::mongo::Collection FitnessStorage::Workouts() const {
  return mongo_pool_->GetCollection(std::string{kWorkoutsCollection});
}

}  // namespace fitness_tracker

USERVER_NAMESPACE_END

db = db.getSiblingDB("fitness_tracker");

// CREATE

db.users.insertOne({
  _id: "u-011",
  username: "newrunner",
  first_name: "Pavel",
  last_name: "Orlov",
  email: "newrunner@example.com",
  password: "password123",
  created_at: "2026-04-20T08:00:00Z"
});

db.exercises.insertOne({
  _id: "e-011",
  name: "Incline Dumbbell Press",
  description: "Upper chest exercise",
  muscle_group: "Chest",
  created_by: "u-011",
  created_at: "2026-04-20T09:00:00Z"
});

db.workouts.insertOne({
  _id: "w-011",
  user_id: "u-011",
  name: "Chest Day",
  date: "2026-04-20",
  exercises: [],
  created_at: "2026-04-20T10:00:00Z"
});

db.workouts.updateOne(
  { _id: "w-011" },
  {
    $push: {
      exercises: {
        exercise_id: "e-011",
        exercise_name: "Incline Dumbbell Press",
        sets: 4,
        reps: 10,
        weight: 28
      }
    }
  }
);

// READ

db.users.find({ username: { $eq: "alexfit" } });

db.users.find({
  $and: [
    { first_name: { $regex: "^Al", $options: "i" } },
    { last_name: { $regex: "ov$", $options: "i" } }
  ]
});

db.exercises.find().sort({ name: 1 });

db.workouts.find({ user_id: { $eq: "u-001" } }).sort({ date: -1 });

db.workouts.find({
  $and: [
    { user_id: { $eq: "u-001" } },
    { date: { $gte: "2026-04-01" } },
    { date: { $lte: "2026-04-30" } }
  ]
}).sort({ date: -1 });

db.exercises.find({ muscle_group: { $in: ["Back", "Chest"] } });
db.workouts.find({ "exercises.weight": { $gt: 70 } });
db.workouts.find({ "exercises.weight": { $lt: 20 } });
db.users.find({ username: { $ne: "alexfit" } });
db.exercises.find({
  $or: [
    { muscle_group: "Arms" },
    { muscle_group: "Core" }
  ]
});

// UPDATE

db.users.updateOne(
  { _id: "u-001" },
  { $set: { email: "alexfit-updated@example.com" } }
);

db.exercises.updateOne(
  { _id: "e-001" },
  { $set: { description: "Updated chest press description" } }
);

db.workouts.updateOne(
  { _id: "w-001" },
  {
    $push: {
      exercises: {
        exercise_id: "e-009",
        exercise_name: "Biceps Curl",
        sets: 3,
        reps: 12,
        weight: 14
      }
    }
  }
);

db.workouts.updateOne(
  { _id: "w-001" },
  { $addToSet: { tags: "strength" } }
);

// DELETE

db.workouts.updateOne(
  { _id: "w-001" },
  { $pull: { exercises: { exercise_id: "e-009" } } }
);

db.workouts.deleteOne({ _id: "w-011" });
db.exercises.deleteOne({ _id: "e-011" });

// AGGREGATION

db.workouts.aggregate([
  {
    $match: {
      user_id: "u-001",
      date: { $gte: "2026-04-01", $lte: "2026-04-30" }
    }
  },
  { $unwind: "$exercises" },
  {
    $group: {
      _id: "$user_id",
      total_workouts: { $addToSet: "$_id" },
      total_exercises: { $sum: 1 },
      total_sets: { $sum: "$exercises.sets" },
      total_reps: { $sum: { $multiply: ["$exercises.sets", "$exercises.reps"] } }
    }
  },
  {
    $project: {
      _id: 0,
      user_id: "$_id",
      total_workouts: { $size: "$total_workouts" },
      total_exercises: 1,
      total_sets: 1,
      total_reps: 1
    }
  },
  { $sort: { user_id: 1 } }
]);

db = db.getSiblingDB("fitness_tracker");

db.createCollection("users");
db.createCollection("exercises");

db.createCollection("workouts", {
  validator: {
    $jsonSchema: {
      bsonType: "object",
      required: ["_id", "user_id", "name", "date", "exercises", "created_at"],
      properties: {
        _id: { bsonType: "string" },
        user_id: { bsonType: "string" },
        name: { bsonType: "string", minLength: 1, maxLength: 200 },
        date: {
          bsonType: "string",
          pattern: "^[0-9]{4}-[0-9]{2}-[0-9]{2}$"
        },
        created_at: { bsonType: "string" },
        exercises: {
          bsonType: "array",
          items: {
            bsonType: "object",
            required: ["exercise_id", "exercise_name", "sets", "reps", "weight"],
            properties: {
              exercise_id: { bsonType: "string" },
              exercise_name: { bsonType: "string", minLength: 1, maxLength: 200 },
              sets: { bsonType: ["int", "long"], minimum: 1, maximum: 100 },
              reps: { bsonType: ["int", "long"], minimum: 1, maximum: 1000 },
              weight: { bsonType: ["double", "int", "long", "decimal"], minimum: 0 }
            }
          }
        }
      }
    }
  },
  validationLevel: "strict",
  validationAction: "error"
});

db.users.createIndex({ username: 1 }, { unique: true });
db.users.createIndex({ email: 1 }, { unique: true });
db.exercises.createIndex({ name: 1 });
db.workouts.createIndex({ user_id: 1, date: -1 });

// Пример невалидной вставки для ручной проверки:
// db.workouts.insertOne({
//   _id: "invalid-workout",
//   user_id: "u-001",
//   name: "",
//   date: "10-04-2026",
//   exercises: [{ exercise_id: "e-001", sets: 0, reps: -1, weight: -5 }],
//   created_at: "2026-04-10T10:00:00Z"
// });

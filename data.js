db = db.getSiblingDB("fitness_tracker");

db.users.deleteMany({});
db.exercises.deleteMany({});
db.workouts.deleteMany({});
db.users.insertMany([
  { _id: "u-001", username: "alexfit", first_name: "Alex", last_name: "Ivanov", email: "alexfit@example.com", hashed_password: "hash-001" },
  { _id: "u-002", username: "mariapower", first_name: "Maria", last_name: "Petrova", email: "mariapower@example.com", hashed_password: "hash-002" },
  { _id: "u-003", username: "denisrun", first_name: "Denis", last_name: "Sokolov", email: "denisrun@example.com", hashed_password: "hash-003" },
  { _id: "u-004", username: "olgagym", first_name: "Olga", last_name: "Smirnova", email: "olgagym@example.com", hashed_password: "hash-004" },
  { _id: "u-005", username: "ivanlift", first_name: "Ivan", last_name: "Volkov", email: "ivanlift@example.com", hashed_password: "hash-005" },
  { _id: "u-006", username: "annaflex", first_name: "Anna", last_name: "Popova", email: "annaflex@example.com", hashed_password: "hash-006" },
  { _id: "u-007", username: "nikitafit", first_name: "Nikita", last_name: "Fedorov", email: "nikitafit@example.com", hashed_password: "hash-007" },
  { _id: "u-008", username: "svetacore", first_name: "Svetlana", last_name: "Morozova", email: "svetacore@example.com", hashed_password: "hash-008" },
  { _id: "u-009", username: "romanbar", first_name: "Roman", last_name: "Lebedev", email: "romanbar@example.com", hashed_password: "hash-009" },
  { _id: "u-010", username: "elenacardio", first_name: "Elena", last_name: "Kuznetsova", email: "elenacardio@example.com", hashed_password: "hash-010" }
]);

db.exercises.insertMany([
  { _id: "e-001", name: "Bench Press", description: "Chest press with barbell", muscle_group: "Chest", created_by: "u-001", created_at: "2026-04-02T09:00:00Z" },
  { _id: "e-002", name: "Squat", description: "Compound leg exercise", muscle_group: "Legs", created_by: "u-002", created_at: "2026-04-02T09:05:00Z" },
  { _id: "e-003", name: "Deadlift", description: "Posterior chain movement", muscle_group: "Back", created_by: "u-003", created_at: "2026-04-02T09:10:00Z" },
  { _id: "e-004", name: "Pull Up", description: "Bodyweight pull exercise", muscle_group: "Back", created_by: "u-004", created_at: "2026-04-02T09:15:00Z" },
  { _id: "e-005", name: "Shoulder Press", description: "Standing overhead press", muscle_group: "Shoulders", created_by: "u-005", created_at: "2026-04-02T09:20:00Z" },
  { _id: "e-006", name: "Barbell Row", description: "Horizontal pull exercise", muscle_group: "Back", created_by: "u-006", created_at: "2026-04-02T09:25:00Z" },
  { _id: "e-007", name: "Lunge", description: "Single-leg movement", muscle_group: "Legs", created_by: "u-007", created_at: "2026-04-02T09:30:00Z" },
  { _id: "e-008", name: "Plank", description: "Core isometric hold", muscle_group: "Core", created_by: "u-008", created_at: "2026-04-02T09:35:00Z" },
  { _id: "e-009", name: "Biceps Curl", description: "Arm isolation movement", muscle_group: "Arms", created_by: "u-009", created_at: "2026-04-02T09:40:00Z" },
  { _id: "e-010", name: "Triceps Pushdown", description: "Cable triceps movement", muscle_group: "Arms", created_by: "u-010", created_at: "2026-04-02T09:45:00Z" }
]);

db.workouts.insertMany([
  { _id: "w-001", user_id: "u-001", name: "Upper Body A", date: "2026-04-10", exercises: [{ exercise_id: "e-001", exercise_name: "Bench Press", sets: 4, reps: 8, weight: 80 }, { exercise_id: "e-006", exercise_name: "Barbell Row", sets: 4, reps: 10, weight: 70 }], created_at: "2026-04-10T07:30:00Z" },
  { _id: "w-002", user_id: "u-002", name: "Leg Day A", date: "2026-04-11", exercises: [{ exercise_id: "e-002", exercise_name: "Squat", sets: 5, reps: 5, weight: 110 }, { exercise_id: "e-007", exercise_name: "Lunge", sets: 3, reps: 12, weight: 20 }], created_at: "2026-04-11T07:30:00Z" },
  { _id: "w-003", user_id: "u-003", name: "Back Focus", date: "2026-04-12", exercises: [{ exercise_id: "e-003", exercise_name: "Deadlift", sets: 4, reps: 6, weight: 120 }, { exercise_id: "e-004", exercise_name: "Pull Up", sets: 4, reps: 8, weight: 0 }], created_at: "2026-04-12T07:30:00Z" },
  { _id: "w-004", user_id: "u-004", name: "Push Session", date: "2026-04-13", exercises: [{ exercise_id: "e-005", exercise_name: "Shoulder Press", sets: 4, reps: 10, weight: 45 }, { exercise_id: "e-001", exercise_name: "Bench Press", sets: 3, reps: 10, weight: 70 }], created_at: "2026-04-13T07:30:00Z" },
  { _id: "w-005", user_id: "u-005", name: "Pull Session", date: "2026-04-14", exercises: [{ exercise_id: "e-004", exercise_name: "Pull Up", sets: 4, reps: 8, weight: 0 }, { exercise_id: "e-006", exercise_name: "Barbell Row", sets: 4, reps: 10, weight: 75 }], created_at: "2026-04-14T07:30:00Z" },
  { _id: "w-006", user_id: "u-006", name: "Core Stability", date: "2026-04-15", exercises: [{ exercise_id: "e-008", exercise_name: "Plank", sets: 3, reps: 60, weight: 0 }, { exercise_id: "e-007", exercise_name: "Lunge", sets: 3, reps: 10, weight: 15 }], created_at: "2026-04-15T07:30:00Z" },
  { _id: "w-007", user_id: "u-007", name: "Upper Body B", date: "2026-04-16", exercises: [{ exercise_id: "e-001", exercise_name: "Bench Press", sets: 4, reps: 6, weight: 85 }, { exercise_id: "e-009", exercise_name: "Biceps Curl", sets: 4, reps: 12, weight: 15 }], created_at: "2026-04-16T07:30:00Z" },
  { _id: "w-008", user_id: "u-008", name: "Leg Day B", date: "2026-04-17", exercises: [{ exercise_id: "e-002", exercise_name: "Squat", sets: 4, reps: 8, weight: 95 }, { exercise_id: "e-007", exercise_name: "Lunge", sets: 3, reps: 12, weight: 18 }], created_at: "2026-04-17T07:30:00Z" },
  { _id: "w-009", user_id: "u-009", name: "Arm Blast", date: "2026-04-18", exercises: [{ exercise_id: "e-009", exercise_name: "Biceps Curl", sets: 4, reps: 12, weight: 15 }, { exercise_id: "e-010", exercise_name: "Triceps Pushdown", sets: 4, reps: 12, weight: 25 }], created_at: "2026-04-18T07:30:00Z" },
  { _id: "w-010", user_id: "u-010", name: "Full Body", date: "2026-04-19", exercises: [{ exercise_id: "e-002", exercise_name: "Squat", sets: 4, reps: 6, weight: 100 }, { exercise_id: "e-001", exercise_name: "Bench Press", sets: 4, reps: 8, weight: 75 }], created_at: "2026-04-19T07:30:00Z" }
]);

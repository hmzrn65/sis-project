-- Student Information System schema.
-- This file is embedded into the C++ binary at build time, so the application
-- can create/upgrade its own schema idempotently (see CMakeLists.txt).
--
-- Keep this file as the single source of truth for the database structure.

CREATE TABLE IF NOT EXISTS students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(100) NOT NULL CHECK (length(btrim(name)) > 0),
    surname     VARCHAR(100) NOT NULL CHECK (length(btrim(surname)) > 0),
    department  VARCHAR(100) NOT NULL CHECK (length(btrim(department)) > 0),
    email       VARCHAR(254) NOT NULL UNIQUE CHECK (position('@' IN email) > 1),
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()
);

CREATE INDEX IF NOT EXISTS idx_students_department
    ON students (department);

# User Manual

The SIS command line manages student records stored in PostgreSQL. Every command
is executed inside the application container through the `./sis` wrapper, so the
same command works on the host and inside CI.

```bash
./sis <command> [options]
```

Run `./sis help`, `./sis help <command>` or `./sis --version` at any time.

---

## 1. Commands at a glance

| Command | Purpose | Required options |
|---|---|---|
| `add` | Insert a new student | `--id`, `--name`, `--surname`, `--dept`, `--email` |
| `list` | Show all students, optionally filtered | — |
| `get` | Show a single student | `--id` |
| `update` | Change one or more fields | `--id` and at least one field |
| `delete` | Remove a student | `--id` |
| `init` | Create or verify the schema | — |
| `help` | Usage information | — |

Options accept both forms: `--dept CSE` and `--dept=CSE`.

## 2. Adding a student

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

```
Student added: 1001
2026-12-01T10:36:42Z [INFO] student added id=1001
```

Rules enforced before the database is touched:

- `id` must be a positive integer and must not exist yet;
- `name`, `surname` and `department` are trimmed, must be 1–100 characters and
  must not contain control characters;
- `email` is trimmed, lower-cased, must match `local@domain.tld`, and must not
  already belong to another student.

PostgreSQL repeats the important checks as `CHECK` and `UNIQUE` constraints, so
a bug in the client cannot corrupt the table.

Errors:

```console
$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
error: student id or email already exists
$ echo $?
5
```

## 3. Listing students

```bash
./sis list
```

```
ID      NAME              SURNAME           DEPARTMENT    EMAIL
----------------------------------------------------------------------------------------
1001    Ali               Yilmaz            CSE           ali@school.edu
1002    Ayse              Demir             EEE           ayse.demir@school.edu
```

Filter by department:

```bash
./sis list --dept CSE
```

The comparison is exact and case-sensitive, matching how departments are stored.
When nothing matches, the command prints `No students found.` and exits `0`.

## 4. Showing one student

```bash
./sis get --id 1001
```

```
ID:         1001
Name:       Ali
Surname:    Yilmaz
Department: CSE
Email:      ali@school.edu
```

An empty result is not an error in `list`, but a missing id is an error in `get`:

```console
$ ./sis get --id 404; echo "exit=$?"
error: student not found: 404
exit=3
```

## 5. Updating a student

Only the fields you pass are changed; the rest keep their values.

```bash
./sis update --id 1001 --dept AI
./sis update --id 1001 --email ali.yilmaz@school.edu --name "Ali Can"
```

```
Student updated: 1001
```

At least one field is required:

```console
$ ./sis update --id 1001
error: update requires at least one of --name, --surname, --dept or --email
```

The update is a single `UPDATE ... RETURNING id` inside a transaction. If the
id does not exist, the command exits `3` and nothing is written. If the new
email belongs to another student, it exits `5` and the row is unchanged.

## 6. Deleting a student

```bash
./sis delete --id 1001
```

```
Student deleted: 1001
```

Deleting a missing id exits `3`:

```console
$ ./sis delete --id 1001; echo "exit=$?"
error: student not found: 1001
exit=3
```

## 7. Schema initialization

`init` executes the embedded `db/schema.sql` inside a transaction. It is safe to
run any number of times.

```bash
./sis init
```

```
Database schema ready.
```

`start.sh` calls it automatically, so you rarely need it by hand. It is useful
after a `reset.sh` followed by a manual container start, and it is the quickest
way to test database connectivity:

```console
$ ./sis init
error: cannot connect to PostgreSQL: connection to server at "sis-db" ...
$ echo $?
4
```

## 8. Exit codes

| Code | Meaning | Typical cause |
|---|---|---|
| `0` | Success | Command completed |
| `1` | Unexpected error | Unhandled exception |
| `2` | Usage or validation error | Bad flag, missing option, invalid email |
| `3` | Not found | `get`, `update` or `delete` on a missing id |
| `4` | Database error | Connection refused, authentication failure, SQL error |
| `5` | Conflict | Duplicate id or email |

Scripts can branch on these values:

```bash
./sis get --id 1001 >/dev/null 2>&1
rc=$?
if [[ $rc -eq 0 ]]; then
  echo "student exists"
elif [[ $rc -eq 3 ]]; then
  echo "student missing"
fi
```

## 9. Logging

Every command writes one structured line to standard error:

```
2026-12-01T10:36:42Z [INFO] student added id=1001
```

The timestamp is UTC and ISO 8601. The level is controlled by
`SIS_LOG_LEVEL` (`DEBUG`, `INFO`, `WARN`, `ERROR`; default `INFO`). The
container is created with the value from `.env`, so changing it requires
recreating the container:

```bash
SIS_LOG_LEVEL=DEBUG ./scripts/stop.sh
SIS_LOG_LEVEL=DEBUG ./scripts/start.sh
```

To keep a log file inside the container, uncomment `SIS_LOG_FILE` in `.env`
(for example `/var/log/sis/sis.log`) and recreate the container. Read it with:

```bash
docker exec sis-app cat /var/log/sis/sis.log
```

Standard output stays reserved for data, which keeps the CLI pipe-friendly:

```bash
./sis list | grep CSE
```

## 10. Common workflows

**Load a few records for a demo**

```bash
./sis add --id 1001 --name Ali    --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name Ayse   --surname Demir  --dept EEE --email ayse@school.edu
./sis add --id 1003 --name Mehmet --surname Kaya   --dept CSE --email mehmet@school.edu
./sis list --dept CSE
```

**Prove that data survives a restart**

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./scripts/stop.sh
./scripts/start.sh
./sis get --id 1001        # still there: the named volume was kept
```

**Start over**

```bash
./scripts/reset.sh --force
./scripts/start.sh
```

**Inspect the database directly** (read-only, through the app's network)

```bash
docker exec -it sis-db psql -U sis -d sis -c 'SELECT * FROM students;'
```

## 11. Getting help

```bash
./sis help
./sis help add
./sis help update
```

If a command fails unexpectedly, `./scripts/status.sh` shows whether the
network, volume, database and application containers are healthy.

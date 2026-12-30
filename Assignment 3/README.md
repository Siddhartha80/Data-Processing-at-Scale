# Assignment 3: NoSQL

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![RocksDB](https://img.shields.io/badge/RocksDB-7.10.2-informational)

Load `subreddits.csv` into the **RocksDB** key-value store and implement batched reads, range iteration and deletion.

📄 [Assignment handout (PDF)](Assignment_%20NoSQL.pdf)

---

## Data Model

RocksDB stores key-value pairs, so each CSV cell becomes one entry, keyed by `<id>_<column_name>`, including the `id` column itself.

| Key | Value |
|---|---|
| `sp_23511_description` | `A CSE 511 example value` |
| `sp_23511_id` | `sp_23511` |

## Implementation

| Function | Behaviour |
|---|---|
| `create_kvs(csv_file_path, db_path)` | Opens or creates the database and loads the CSV with `WriteBatch`, 1,000 rows per batch |
| `multi_get(db, keys)` | Reads several keys with `MultiGet`, returning values in input order |
| `iterate_over_range(db, start_key, end_key)` | Returns `display_name` values for `start_key <= id < end_key`, in ascending key order |
| `delete_key(db, key)` | Calls `Delete` on the exact key |

## Setup & Usage

Requires RocksDB 7.10.2 and a C++17 compiler. Get the template files (`Makefile`, `tester.cc`, `assignment-nosql.hpp`, `csv.hpp`) from the course, put them in this folder with `subreddits.csv`, set `ROCKSDB_DIR` in the `Makefile`, then run:

```bash
mkdir -p test
make
./tester
```

## Grading Breakdown

| Part | Points |
|---|---:|
| Data loading | 25 |
| MultiGet | 25 |
| Iterator | 35 |
| Delete | 15 |

## Repository Contents

```text
Assignment 3/
├── README.md
├── Assignment_ NoSQL.pdf    # assignment handout
└── assignment-nosql.cc      # solution
```

---

*CSE 511: Data Processing at Scale, Arizona State University. The assignment handout is course material and is credited to its author, Zhichao Cao, Ph.D.*

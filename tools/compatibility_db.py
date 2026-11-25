"""Build a fresh SQLite compatibility index from an SDK script inventory."""
import argparse
import csv
import pathlib
import sqlite3
import tempfile


def build(inventory, output, report):
    with tempfile.TemporaryDirectory(prefix="eu4-registry-", dir=output.parent) as scratch:
        database = pathlib.Path(scratch) / "staging.sqlite"
        db = sqlite3.connect(database)
        try:
            db.executescript("""
                CREATE TABLE observed(
                    category TEXT NOT NULL, key TEXT NOT NULL, file TEXT NOT NULL,
                    line INTEGER NOT NULL, parent TEXT NOT NULL, argument_shape TEXT NOT NULL
                );
                CREATE TABLE verification(
                    category TEXT NOT NULL, key TEXT NOT NULL, valid_scopes TEXT, argument_types TEXT,
                    semantics TEXT, related_modifiers TEXT, dependencies TEXT, regression_tests TEXT,
                    implementation_status TEXT NOT NULL DEFAULT 'unassessed',
                    PRIMARY KEY(category,key)
                );
            """)
            with inventory.open(encoding="utf-8", errors="replace", newline="") as source:
                rows = csv.DictReader(source, delimiter="\t", quoting=csv.QUOTE_NONE)
                db.executemany("INSERT INTO observed VALUES(?,?,?,?,?,?)",
                               ((r["category"], r["key"], r["file"], int(r["line"]),
                                 r["parent"], r["argument_shape"]) for r in rows))
            db.executescript("""
                CREATE INDEX observed_command ON observed(category,key);
                CREATE VIEW command_frequency AS
                    SELECT category,key,count(*) AS occurrences,count(DISTINCT file) AS files
                    FROM observed WHERE category IN ('trigger_context','effect_context','scope_candidate')
                    GROUP BY category,key;
            """)
            db.commit()
            ranked = db.execute("""
                SELECT c.category,c.key,c.occurrences,c.files,
                       coalesce(v.implementation_status,'unassessed')
                FROM command_frequency c LEFT JOIN verification v USING(category,key)
                WHERE coalesce(v.implementation_status,'unassessed') <> 'implemented'
                ORDER BY occurrences DESC,c.category,c.key LIMIT 100
            """).fetchall()
        finally:
            db.close()
        database.replace(output)
    with report.open("w", encoding="utf-8", newline="") as destination:
        writer = csv.writer(destination, delimiter="\t")
        writer.writerow(("observed_context", "key", "occurrences", "files", "implementation_status"))
        writer.writerows(ranked)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("inventory", "database", "report"):
        parser.add_argument(key, type=pathlib.Path)
    args = parser.parse_args()
    build(args.inventory, args.database, args.report)

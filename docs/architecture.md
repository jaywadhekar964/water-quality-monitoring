# System Architecture

```text
Users (technician / engineer / supervisor)
                    |
                    v
             +-------------+
             |    ui.c     |
             | menu + I/O  |
             +------+------+ 
                    |
         +----------+-----------+
         |          |           |
         v          v           v
   +----------+ +---------+ +-----------+
   | record.c | | report.c| |file_handler|
   | CRUD     | | sorting | | load/save |
   | status   | | summary | +-----+-----+
   | stats    | +----+----+       |
   +----+-----+      |            v
        |            |      data/sample_data.txt
        v            v
   +--------------------+
   |   validation.c     |
   | ID/date/range/text |
   +--------------------+

main.c owns application lifecycle:
initialise -> load -> ui_run_menu -> save -> exit
```

The data flow is intentionally one-way at module boundaries: the UI coordinates actions, the record module owns business rules, validation provides reusable checks, and file/report modules serialize or present the store. No module owns a second copy of the authoritative record store.

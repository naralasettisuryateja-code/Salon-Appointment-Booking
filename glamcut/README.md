# GlamCut – Salon Appointment & Billing System (C)
Build & run:  `gcc salon.c -o glamcut && ./glamcut`   (Windows: `gcc salon.c -o glamcut.exe`)

| # | Feature |
|---|---------|
| 1 | Store services with price and time (add / edit) |
| 2 | Book an appointment only in a free slot (service duration = consecutive 30-min slots) |
| 3 | Cancel or change (move to another stylist/time) – old slot auto-freed |
| 4 | Print GST bill + day-sale report (per stylist & total) |
| ★ | Free-slot colour grid & free time ranges for every stylist |

Data is saved automatically in `glamcut.dat`. Delete it to reset.
Concepts: structs, arrays, file I/O (fwrite/fread), input validation, modular functions.

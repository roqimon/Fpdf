# SDD ledger — plan: design/implementation-plan.md

Design and plan approved by user: “lanjut esekusi”, 11 December 2026.

Execution: inline, using executing-plans. Backup: backups/pre-redesign.

Pre-flight: tasks 2/3/6 share document identity, cancellation and PDFium serialization; task 4/5/7 share command IDs and per-tab state. Keep existing main.cpp adapters while extracting pure geometry/layout policy and a managed worker.

Ruling: no Git worktree/commits — workspace has no Git repository and the approved plan explicitly permits direct execution with backups.

Ruling: retain synchronous short UI PDFium operations under the same mutex as the worker, rather than blocking UI on round-trip jobs for character hit-testing — preserves gesture latency and serial ownership; open/print can still briefly block and this limitation must be measured/reported.

Installed root executable on 2026-12-11 after fresh build and CTest pass (reader_core and reader_integration). SHA256 matched build output. Confirmed root executable visually shows redesigned toolbar and canvas; fixed empty-state button stacking before final install.

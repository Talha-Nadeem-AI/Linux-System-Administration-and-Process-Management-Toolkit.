# Linux System Administration Toolkit (OS Project)

A menu-driven C++ program for Ubuntu that shows system info, manages processes and files, and demonstrates fork(), exec(), wait(), waitpid(), exit() and file permissions.

## Files
- `main.cpp` - the main toolkit
- `hello_program.cpp` - small program that the toolkit runs using exec()
- `Makefile` - builds both

## How to build
```
sudo apt install build-essential     # only if g++ is not installed
make
```
or by hand:
```
g++ -Wall -o toolkit main.cpp
g++ -Wall -o hello_program hello_program.cpp
```

## How to run
```
./toolkit
```
Keep `toolkit` and `hello_program` in the same folder and run from that folder.

## Menu
1. System Information
2. Process Monitoring
3. File and Directory Management
4. Process Creation (fork)
5. Process Execution (exec)
6. Process Termination and Synchronization
7. File Permissions Management
8. Advanced Features
   - System Health Report (saved to `health_report.txt`)
   - Automatic Backup (copies into `backup/`)
   - Execution Log (every action saved in `toolkit.log`)
   - Permission Analyzer
   - Integration Challenge (Student File Processing System)
9. Exit

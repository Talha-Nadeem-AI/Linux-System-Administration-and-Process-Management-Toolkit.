// Linux System Administration and Process Management Toolkit
// OS Major Project - CUSIT
//
// Compile:  g++ -Wall -o toolkit main.cpp
//           g++ -Wall -o hello_program hello_program.cpp
// Run:      ./toolkit

#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <csignal>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>

using namespace std;

// ---------------------------------------------------------------
// Helper functions
// ---------------------------------------------------------------

// returns current date and time as a string
string getTime()
{
    time_t now = time(0);
    char buf[30];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return buf;
}

// writes every operation into toolkit.log (Execution Log feature)
void writeLog(string action)
{
    ofstream log("toolkit.log", ios::app);
    log << "[" << getTime() << "] " << action << endl;
}

// runs a linux command and returns its output (used in modules 1-3)
string runCommand(string cmd)
{
    string result = "";
    char line[256];
    FILE *pipe = popen(cmd.c_str(), "r");
    if (pipe == NULL)
        return "";
    while (fgets(line, sizeof(line), pipe) != NULL)
        result += line;
    pclose(pipe);

    // remove the last newline
    if (!result.empty() && result[result.size() - 1] == '\n')
        result.erase(result.size() - 1);
    return result;
}

// reads a number from the user and keeps asking until it is valid
int getChoice(int min, int max)
{
    string input;
    while (true) {
        cout << "Enter your choice: ";
        if (!getline(cin, input)) {        // user pressed Ctrl+D
            cout << "\nExiting..." << endl;
            exit(0);
        }

        bool isNumber = !input.empty();
        for (int i = 0; i < (int)input.size(); i++) {
            if (!isdigit(input[i]))
                isNumber = false;
        }

        if (isNumber && input.size() < 9) {
            int n = stoi(input);
            if (n >= min && n <= max)
                return n;
        }
        cout << "Invalid choice! Please enter a number from " << min << " to " << max << ".\n";
    }
}

// reads a line of text from the user
string getText(string message)
{
    string text;
    cout << message;
    if (!getline(cin, text)) {
        cout << "\nExiting..." << endl;
        exit(0);
    }
    return text;
}

// file names must stay inside the project folder,
// so we don't allow paths like /etc/passwd or ../file
bool isValidName(string name)
{
    if (name.empty()) {
        cout << "Error: name cannot be empty.\n";
        return false;
    }
    if (name[0] == '/' || name.find("..") != string::npos) {
        cout << "Error: you can only use files inside the project folder.\n";
        return false;
    }
    // only allow simple characters (also keeps popen commands safe)
    for (int i = 0; i < (int)name.size(); i++) {
        char c = name[i];
        if (!isalnum(c) && c != '.' && c != '_' && c != '-' && c != '/') {
            cout << "Error: use only letters, numbers, '.', '_', '-' or '/' in names.\n";
            return false;
        }
    }
    return true;
}

bool fileExists(string name)
{
    struct stat info;
    return stat(name.c_str(), &info) == 0;
}

// copies one file to another, returns true if it worked
bool copyFile(string source, string dest)
{
    ifstream in(source, ios::binary);
    ofstream out(dest, ios::binary);
    if (!in || !out)
        return false;
    out << in.rdbuf();
    return true;
}

// returns permissions of a file as a number like 644 (or -1 on error)
int getPermissions(string name)
{
    struct stat info;
    if (stat(name.c_str(), &info) != 0)
        return -1;
    int p = info.st_mode & 0777;
    return (p / 64) * 100 + ((p / 8) % 8) * 10 + (p % 8);   // octal digits as decimal
}

void pressEnter()
{
    getText("\nPress Enter to continue...");
}

// ---------------------------------------------------------------
// Module 1: System Information
// ---------------------------------------------------------------
void systemInfo()
{
    cout << "\n-------- SYSTEM INFORMATION --------\n\n";
    cout << "Username: " << runCommand("whoami") << endl;
    cout << "Operating System: " << runCommand("uname -o") << " (" << runCommand("uname -r") << ")\n";
    cout << "Date and Time: " << runCommand("date") << endl;
    cout << "CPU Information: " << runCommand("lscpu | grep 'Model name' | cut -d ':' -f2 | xargs") << endl;
    cout << "Memory Usage: " << runCommand("free -h | awk '/Mem:/ {print $3 \" used of \" $2}'") << endl;
    cout << "Disk Usage: " << runCommand("df -h . | awk 'NR==2 {print $5 \" (\" $3 \" of \" $2 \")\"}'") << endl;
    cout << "System Uptime: " << runCommand("uptime -p") << endl;

    cout << "\nSystem information displayed successfully!\n";
    writeLog("Displayed system information");
}

// ---------------------------------------------------------------
// Module 2: Process Monitoring
// ---------------------------------------------------------------
void processMonitoring()
{
    cout << "\n-------- PROCESS MONITORING --------\n\n";
    cout << "1. Display Running Processes\n";
    cout << "2. Search for a Process\n";
    cout << "3. Display Process IDs\n";
    cout << "4. Terminate a Process\n";
    cout << "5. Back\n\n";
    int choice = getChoice(1, 5);

    if (choice == 1) {
        cout << runCommand("ps -e -o pid,user,stat,comm | head -n 20") << endl;
        writeLog("Displayed running processes");
    }
    else if (choice == 2) {
        string name = getText("Enter process name: ");
        if (!isValidName(name)) return;

        string result = runCommand("pgrep -l " + name);
        if (result == "") {
            cout << "\nProcess not found!\n";
        } else {
            cout << "\nProcess Found!\n";
            cout << "PID   NAME\n" << result << endl;
        }
        writeLog("Searched for process: " + name);
    }
    else if (choice == 3) {
        cout << "\nThis program's PID: " << getpid() << endl;
        cout << "Parent PID (the terminal): " << getppid() << endl;
        cout << "\nYour processes:\n" << runCommand("ps -u $(whoami) -o pid,ppid,comm | head -n 15") << endl;
        writeLog("Displayed process IDs");
    }
    else if (choice == 4) {
        string input = getText("Enter PID to terminate: ");
        int pid = atoi(input.c_str());

        if (pid <= 1 || pid == getpid()) {
            cout << "Error: invalid PID (you can't kill PID 1 or this program).\n";
            return;
        }

        // kill() sends the SIGTERM signal to the process
        if (kill(pid, SIGTERM) == 0) {
            cout << "Process " << pid << " terminated successfully!\n";
            writeLog("Terminated process " + to_string(pid));
        }
        else if (errno == ESRCH)
            cout << "Error: process " << pid << " does not exist.\n";
        else if (errno == EPERM)
            cout << "Error: permission denied, cannot terminate process " << pid << ".\n";
        else
            cout << "Error: " << strerror(errno) << endl;
    }
}

// ---------------------------------------------------------------
// Module 3: File and Directory Management
// ---------------------------------------------------------------
void fileManagement()
{
    cout << "\n-------- FILE MANAGEMENT --------\n\n";
    cout << "1. Create File\n";
    cout << "2. Create Directory\n";
    cout << "3. Copy File\n";
    cout << "4. Rename / Move File\n";
    cout << "5. Delete File\n";
    cout << "6. List Files\n";
    cout << "7. File Information\n";
    cout << "8. Back\n\n";
    int choice = getChoice(1, 8);
    if (choice == 8) return;

    if (choice == 6) {
        cout << runCommand("ls -l") << endl;
        writeLog("Listed files");
        return;
    }

    string name = getText("Enter file name: ");
    if (!isValidName(name)) return;

    if (choice == 1) {
        if (fileExists(name)) {
            cout << "Error: a file with this name already exists!\n";
            return;
        }
        ofstream file(name);
        if (!file) {
            cout << "Error: could not create the file.\n";
            return;
        }
        cout << "File created successfully!\n";
        writeLog("Created file " + name);
    }
    else if (choice == 2) {
        if (mkdir(name.c_str(), 0755) == 0) {
            cout << "Directory created successfully!\n";
            writeLog("Created directory " + name);
        }
        else if (errno == EEXIST)
            cout << "Error: directory already exists!\n";
        else
            cout << "Error: " << strerror(errno) << endl;
    }
    else if (choice == 3 || choice == 4) {
        if (!fileExists(name)) {
            cout << "Error: file does not exist!\n";
            return;
        }
        string newName = getText("Enter new file name: ");
        if (!isValidName(newName)) return;
        if (fileExists(newName)) {
            cout << "Error: a file named " << newName << " already exists!\n";
            return;
        }

        if (choice == 3) {
            if (copyFile(name, newName)) {
                cout << "File copied successfully!\n";
                writeLog("Copied " + name + " to " + newName);
            } else
                cout << "Error: copy failed.\n";
        } else {
            if (rename(name.c_str(), newName.c_str()) == 0) {
                cout << "File renamed successfully!\n";
                writeLog("Renamed " + name + " to " + newName);
            } else
                cout << "Error: " << strerror(errno) << endl;
        }
    }
    else if (choice == 5) {
        if (name == "main.cpp" || name == "toolkit" || name == "hello_program") {
            cout << "Error: you can't delete the project's own files.\n";
            return;
        }
        if (!fileExists(name)) {
            cout << "Error: file does not exist!\n";
            return;
        }
        string sure = getText("Are you sure? (y/n): ");
        if (sure != "y") return;

        if (remove(name.c_str()) == 0) {
            cout << "File deleted successfully!\n";
            writeLog("Deleted " + name);
        } else
            cout << "Error: " << strerror(errno) << endl;
    }
    else if (choice == 7) {
        if (!fileExists(name)) {
            cout << "Error: file does not exist!\n";
            return;
        }
        cout << runCommand("stat " + name) << endl;
        writeLog("Viewed info of " + name);
    }
}

// ---------------------------------------------------------------
// Module 4: Process Creation using fork()
// ---------------------------------------------------------------
void processCreation()
{
    cout << "\n-------- PROCESS CREATION --------\n\n";
    cout << "Creating child processes...\n\n";
    cout << "Parent PID: " << getpid() << "\n\n";

    for (int i = 1; i <= 2; i++) {
        cout.flush();          // flush before fork so text is not printed twice
        pid_t pid = fork();

        if (pid < 0) {
            cout << "Error: fork failed!\n";
            return;
        }
        if (pid == 0) {
            // child process
            cout << "Child " << i << " PID: " << getpid() << " (Parent: " << getppid() << ")\n";
            if (i == 1) {
                int sum = 0;
                for (int n = 1; n <= 100; n++) sum += n;
                cout << "Child 1: Sum of 1 to 100 = " << sum << endl;
            } else {
                long fact = 1;
                for (int n = 1; n <= 10; n++) fact *= n;
                cout << "Child 2: Factorial of 10 = " << fact << endl;
            }
            cout << "Child " << i << ": Task completed.\n";
            exit(0);
        }
        // parent waits for this child before making the next one
        waitpid(pid, NULL, 0);
    }

    cout << "\nParent: Both child processes completed.\n";
    writeLog("Created 2 child processes with fork()");
}

// ---------------------------------------------------------------
// Module 5: Process Execution using exec()
// ---------------------------------------------------------------
void processExecution()
{
    cout << "\n-------- PROCESS EXECUTION --------\n\n";
    cout << "1. Run hello_program with execl()\n";
    cout << "2. Run 'ls -l' with execlp()\n";
    cout << "3. Try to run a program that doesn't exist (failure case)\n";
    cout << "4. Back\n\n";
    int choice = getChoice(1, 4);
    if (choice == 4) return;

    cout << "\nBefore exec() call\n";
    cout << "Executing another program...\n\n";
    cout.flush();

    pid_t pid = fork();
    if (pid == 0) {
        // child replaces itself with another program
        if (choice == 1)
            execl("./hello_program", "hello_program", NULL);
        else if (choice == 2)
            execlp("ls", "ls", "-l", NULL);
        else
            execl("./no_such_program", "no_such_program", NULL);

        // we only reach this line if exec() failed
        cout << "exec() failed: " << strerror(errno) << endl;
        exit(1);
    }

    int status;
    waitpid(pid, &status, 0);

    if (WEXITSTATUS(status) == 0)
        cout << "\nExecution completed.\n";
    else
        cout << "\nExecution failed (exit status " << WEXITSTATUS(status) << ").\n";

    cout << "\nNote: code written after a successful exec() never runs, because exec()\n"
         << "replaces the whole program in that process with the new program.\n"
         << "exec() only returns if it fails.\n";
    writeLog("Ran exec() demo, option " + to_string(choice));
}

// ---------------------------------------------------------------
// Module 6: Process Termination and Synchronization
// ---------------------------------------------------------------
void processSynchronization()
{
    cout << "\n-------- PROCESS SYNCHRONIZATION --------\n\n";
    cout << "1. exit(0) and exit(1) with wait()\n";
    cout << "2. Parent waits for child with waitpid()\n";
    cout << "3. Orphan Process\n";
    cout << "4. Zombie Process\n";
    cout << "5. Explain Normal vs Orphan vs Zombie\n";
    cout << "6. Back\n\n";
    int choice = getChoice(1, 6);
    int status;

    if (choice == 1) {
        for (int code = 0; code <= 1; code++) {
            cout.flush();
            if (fork() == 0) {
                cout << "Child " << getpid() << " calling exit(" << code << ")\n";
                exit(code);
            }
            pid_t done = wait(&status);
            cout << "Parent: child " << done << " finished with exit status "
                 << WEXITSTATUS(status) << endl;
        }
        writeLog("Demonstrated exit(0) and exit(1)");
    }
    else if (choice == 2) {
        cout.flush();
        pid_t pid = fork();
        if (pid == 0) {
            cout << "Child: Performing task...\n";
            sleep(2);
            cout << "Child: Task completed.\n";
            cout << "Child: Terminating.\n";
            exit(0);
        }
        cout << "Parent: Waiting for child...\n" << endl;   // endl flushes the output
        waitpid(pid, &status, 0);
        cout << "\nParent: Child process finished.\n";
        if (WIFEXITED(status))
            cout << "Child Exit Status: " << WEXITSTATUS(status) << endl;
        writeLog("Demonstrated waitpid()");
    }
    else if (choice == 3) {
        // the middle process makes a child and then exits right away,
        // so its child becomes an orphan
        cout.flush();
        pid_t middle = fork();
        if (middle == 0) {
            if (fork() == 0) {
                cout << "Orphan child: my parent is " << getppid() << endl;
                sleep(2);
                cout << "Orphan child: my parent is now " << getppid()
                     << " (adopted by init/systemd)\n";
                exit(0);
            }
            sleep(1);
            cout << "Parent " << getpid() << " is exiting without waiting\n";
            exit(0);
        }
        waitpid(middle, NULL, 0);
        sleep(3);   // give the orphan time to print
        cout << "\nThe child kept running after its parent died, so it became an orphan.\n";
        writeLog("Demonstrated orphan process");
    }
    else if (choice == 4) {
        cout.flush();
        pid_t pid = fork();
        if (pid == 0) {
            cout << "Child " << getpid() << " is exiting now\n";
            exit(0);
        }
        sleep(1);   // parent does NOT call wait() yet
        cout << "\nChild has exited but parent hasn't called wait():\n";
        cout << runCommand("ps -o pid,ppid,stat,comm -p " + to_string(pid)) << endl;
        cout << "STAT 'Z' means the child is a ZOMBIE.\n";

        waitpid(pid, NULL, 0);   // now clean it up
        cout << "Parent called waitpid(), the zombie is removed.\n";
        writeLog("Demonstrated zombie process");
    }
    else if (choice == 5) {
        cout << "\nNormal termination: the child finishes and the parent calls wait()\n"
             << "  to collect its exit status. Nothing is left behind.\n\n"
             << "Orphan process: the parent finishes BEFORE the child. The child keeps\n"
             << "  running and is adopted by init/systemd, which cleans it up later.\n\n"
             << "Zombie process: the child finishes but the parent has NOT called wait()\n"
             << "  yet. The child is dead but its entry stays in the process table\n"
             << "  (shown as 'Z' / <defunct>) until the parent calls wait().\n";
    }
}

// ---------------------------------------------------------------
// Module 7: File Permissions
// ---------------------------------------------------------------
void filePermissions()
{
    cout << "\n-------- FILE PERMISSIONS --------\n\n";
    cout << "1. Change Permissions\n";
    cout << "2. Explain Read, Write, Execute\n";
    cout << "3. Back\n\n";
    int choice = getChoice(1, 3);

    if (choice == 2) {
        cout << "\nr (read = 4)    : you can open and read the file\n"
             << "w (write = 2)   : you can change the file\n"
             << "x (execute = 1) : you can run the file as a program\n\n"
             << "Each digit is for owner, group and others (add the numbers):\n"
             << "  755 = rwxr-xr-x  owner can do everything, others can read and run\n"
             << "  644 = rw-r--r--  owner can read/write, others can only read\n"
             << "  700 = rwx------  only the owner can access it\n";
        return;
    }
    if (choice == 3) return;

    string name = getText("Enter file name: ");
    if (!isValidName(name)) return;

    int current = getPermissions(name);
    if (current == -1) {
        cout << "Error: file does not exist!\n";
        return;
    }
    cout << "\nCurrent Permissions: " << current << endl;

    string perm = getText("Enter new permissions (e.g. 755, 644, 700): ");
    bool valid = perm.size() == 3;
    for (int i = 0; i < (int)perm.size(); i++) {
        if (perm[i] < '0' || perm[i] > '7')
            valid = false;
    }
    if (!valid) {
        cout << "Error: permissions must be 3 digits from 0 to 7.\n";
        return;
    }

    // strtol with base 8 turns "755" into the octal number 0755
    if (chmod(name.c_str(), strtol(perm.c_str(), NULL, 8)) == 0) {
        cout << "\nPermissions updated successfully!\n";
        cout << "New Permissions: " << getPermissions(name) << endl;
        writeLog("Changed permissions of " + name + " to " + perm);
    } else {
        cout << "Error: permission change failed: " << strerror(errno) << endl;
    }
}

// ---------------------------------------------------------------
// Advanced Features
// ---------------------------------------------------------------

// Feature 1: System Health Report (saved to a file)
void healthReport()
{
    ofstream report("health_report.txt");
    report << "SYSTEM HEALTH REPORT - " << getTime() << "\n\n";
    report << "CPU:    " << runCommand("lscpu | grep 'Model name' | cut -d ':' -f2 | xargs") << "\n";
    report << "Memory: " << runCommand("free -h | awk '/Mem:/ {print $3 \" used of \" $2}'") << "\n";
    report << "Disk:   " << runCommand("df -h . | awk 'NR==2 {print $5 \" used\"}'") << "\n";
    report << "Uptime: " << runCommand("uptime -p") << "\n";
    report.close();

    cout << "\n" << runCommand("cat health_report.txt") << endl;
    cout << "\nReport saved to health_report.txt\n";
    writeLog("Generated health report");
}

// Feature 2: Automatic Backup
bool backupFile(string name)
{
    mkdir("backup", 0755);   // ok if it already exists
    string backupName = "backup/" + name.substr(name.find_last_of('/') + 1) + ".bak";
    if (copyFile(name, backupName)) {
        cout << "Backup created: " << backupName << endl;
        writeLog("Backed up " + name);
        return true;
    }
    cout << "Error: backup failed.\n";
    return false;
}

// Feature 4: Permission Analyzer
void permissionAnalyzer()
{
    string name = getText("Enter file name: ");
    if (!isValidName(name)) return;

    struct stat info;
    if (stat(name.c_str(), &info) != 0) {
        cout << "Error: file does not exist!\n";
        return;
    }
    int m = info.st_mode;
    string who[3] = {"Owner ", "Group ", "Others"};
    int read[3]  = {S_IRUSR, S_IRGRP, S_IROTH};
    int write[3] = {S_IWUSR, S_IWGRP, S_IWOTH};
    int exec[3]  = {S_IXUSR, S_IXGRP, S_IXOTH};

    cout << "\n         Read  Write  Execute\n";
    for (int i = 0; i < 3; i++) {
        cout << who[i] << "   " << (m & read[i] ? "Yes " : "No  ")
             << "  " << (m & write[i] ? "Yes  " : "No   ")
             << "  " << (m & exec[i] ? "Yes" : "No") << endl;
    }
    writeLog("Analyzed permissions of " + name);
}

// Integration Challenge: Student File Processing System
void integrationChallenge()
{
    cout << "\n-------- STUDENT FILE PROCESSING SYSTEM --------\n\n";

    cout << "Step 1: Creating directory StudentRecords\n";
    if (mkdir("StudentRecords", 0755) != 0 && errno != EEXIST) {
        cout << "Error: " << strerror(errno) << endl;
        return;
    }

    cout << "Step 2: Creating StudentRecords/student.txt\n";
    ofstream file("StudentRecords/student.txt");
    file << "101 Ali 85\n102 Sara 90\n103 Ahmed 78\n";
    file.close();

    cout << "Step 3: Setting permission to 644\n";
    chmod("StudentRecords/student.txt", 0644);
    cout << "        Permissions are now " << getPermissions("StudentRecords/student.txt") << endl;

    cout << "Step 4: Creating child process with fork()\n";
    cout.flush();
    pid_t pid = fork();

    if (pid == 0) {
        cout << "Step 5: Child (PID " << getpid() << ") running hello_program with exec()\n\n";
        cout.flush();
        execl("./hello_program", "hello_program", "StudentRecords/student.txt", NULL);
        cout << "exec() failed: " << strerror(errno) << endl;
        exit(1);
    }

    int status;
    waitpid(pid, &status, 0);
    cout << "\nStep 6: Parent waited for child using waitpid()\n";

    cout << "Step 7: Child " << pid << " finished with exit status " << WEXITSTATUS(status) << endl;

    cout << "Step 8: Creating backup of student file\n        ";
    backupFile("StudentRecords/student.txt");

    cout << "\nStudent File Processing System completed!\n";
    writeLog("Ran integration challenge");
}

void advancedFeatures()
{
    cout << "\n-------- ADVANCED FEATURES --------\n\n";
    cout << "1. System Health Report\n";
    cout << "2. Automatic Backup\n";
    cout << "3. View Execution Log\n";
    cout << "4. Permission Analyzer\n";
    cout << "5. Integration Challenge (Student File Processing)\n";
    cout << "6. Back\n\n";
    int choice = getChoice(1, 6);

    if (choice == 1)
        healthReport();
    else if (choice == 2) {
        string name = getText("Enter file name to back up: ");
        if (isValidName(name)) {
            if (fileExists(name)) backupFile(name);
            else cout << "Error: file does not exist!\n";
        }
    }
    else if (choice == 3)
        cout << "\n" << runCommand("tail -n 20 toolkit.log") << endl;
    else if (choice == 4)
        permissionAnalyzer();
    else if (choice == 5)
        integrationChallenge();
}

// ---------------------------------------------------------------
// Main Menu
// ---------------------------------------------------------------
int main()
{
    writeLog("Program started");

    while (true) {
        cout << "\n========================================\n";
        cout << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
        cout << "========================================\n\n";
        cout << "1. System Information\n";
        cout << "2. Process Monitoring\n";
        cout << "3. File and Directory Management\n";
        cout << "4. Process Creation (fork)\n";
        cout << "5. Process Execution (exec)\n";
        cout << "6. Process Termination and Synchronization\n";
        cout << "7. File Permissions Management\n";
        cout << "8. Advanced Features\n";
        cout << "9. Exit\n\n";

        int choice = getChoice(1, 9);

        switch (choice) {
            case 1: systemInfo(); break;
            case 2: processMonitoring(); break;
            case 3: fileManagement(); break;
            case 4: processCreation(); break;
            case 5: processExecution(); break;
            case 6: processSynchronization(); break;
            case 7: filePermissions(); break;
            case 8: advancedFeatures(); break;
            case 9:
                cout << "Goodbye!\n";
                writeLog("Program exited");
                return 0;
        }
        pressEnter();
    }
}

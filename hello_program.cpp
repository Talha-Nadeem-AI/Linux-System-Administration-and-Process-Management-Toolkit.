// hello_program.cpp
// A small separate program that the toolkit runs using exec().
// Compile: g++ -Wall -o hello_program hello_program.cpp

#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>

using namespace std;

int main(int argc, char *argv[])
{
    cout << "Hello from the executed program!" << endl;

    // the PID is the same as the child that called exec(),
    // because exec() does not make a new process
    cout << "My PID: " << getpid() << ", My Parent PID: " << getppid() << endl;

    // if a file name was given, print the file
    if (argc > 1) {
        ifstream file(argv[1]);
        if (!file) {
            cout << "Could not open " << argv[1] << endl;
            return 1;
        }
        cout << "\nContents of " << argv[1] << ":" << endl;
        string line;
        while (getline(file, line))
            cout << "  " << line << endl;
    }
    return 0;
}

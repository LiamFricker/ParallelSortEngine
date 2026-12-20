#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <cstdio>
#include <cmath>
#include <unistd.h>
#include <sys/wait.h>

#include "p1_process.h"
#include "p1_threads.h"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>

using namespace std;

// This file implements the multi-processing logic for the project




// This function should be called in each child process right after forking
// The input vector should be a subset of the original files vector
void process_classes(vector<string> classes, int num_threads) {
  printf("Child process is created. (pid: %d)\n", getpid());
  // Each process should use the sort function which you have defined  		
  // in the p1_threads.cpp for multithread sorting of the data. 

  for (int i = 0; i < classes.size(); i++) {
    // get all the input/output file names here
    string class_name = classes[i];
    char buffer[40];
    sprintf(buffer, "input/%s.csv", class_name.c_str());
    string input_file_name(buffer);

    sprintf(buffer, "output/%s_sorted.csv", class_name.c_str());
    string output_sorted_file_name(buffer);

    sprintf(buffer, "output/%s_stats.csv", class_name.c_str());
    string output_stats_file_name(buffer);

    vector<student> students;
    // Your implementation goes here, you will need to implement:
    // File I/O
    //  - This means reading the input file, and creating a list of students,
    //  see p1_process.h for the definition of the student struct
    //
    //  - Also, once the sorting is done and the statistics are generated, this means
    //  creating the appropritate output files
    //
    // Multithreaded Sorting
    //  - See p1_thread.cpp and p1_thread.h
    //
    //  - The code to run the sorter has already been provided
    //
    // Generating Statistics Average,Median,Std. Dev
    //  - This can be done after sorting or during

    vector<int> grades;
    //cerr << "Entering " << input_file_name.c_str() << "... \n";
    ifstream file(input_file_name.c_str());
    double total = 0;
    if (file.is_open()) {
        string line;
        getline(file, line);
        
        while (getline(file, line)) {
            int comma = line.find(",");
            double grade;
            unsigned long id;
            
            stringstream id_ss(line.substr(0, comma));
            id_ss >> id;
            stringstream grade_ss(line.substr(comma+1, string::npos));
            grade_ss >> grade;
            total+=grade;
            grades.push_back(grade);
            students.push_back(student(id, grade));
        }
        file.close();
    } else {
        cout << "Error opening file" << endl;
    }
    
    // Run multi threaded sort 
    ParallelMergeSorter sorter(students, num_threads);
    vector<student> sorted = sorter.run_sort();

    double median, mean, std_dev;
    int arr_size = grades.size();
    if (arr_size > 1){
      int midpoint = ceil(arr_size / 2.0); //Verify there's no rounding error here
      if (midpoint % 2 == 0){ 
        median = (sorted[midpoint-1].grade + sorted[midpoint].grade)/2;
      }
      else{
        median = sorted[midpoint-1].grade;
      }
    
      mean = total / (arr_size);
      total = 0;
      for(int i = 0; i < arr_size; ++i){
        total += pow(sorted[i].grade - mean, 2);
      }
      std_dev = pow(total / (arr_size), 0.5);
    }
    else if (arr_size == 1) {
      median = sorted[0].grade;
      mean = sorted[0].grade;
      std_dev = 0;
    }
    
    ofstream sorted_file;
    sorted_file.open(output_sorted_file_name.c_str());
    sorted_file << "Rank,Student ID,Grade\n";
    for(int i = 0; i < arr_size; i++){
      sorted_file << i+1 << ',' << sorted[i].id << ',' << setprecision(12) << sorted[i].grade << endl;
    }
    sorted_file.close();

    ofstream stats_file;
    stats_file.open(output_stats_file_name.c_str());
    stats_file << "Average,Median,Std. Dev\n";
    
    stats_file << std::fixed;
    stats_file << setprecision(3) << mean << ',' << median << ',' << std_dev;
    
    stats_file.close();
  }

  // child process done, exit the program
  printf("Child process is terminated. (pid: %d)\n", getpid());
  exit(0);
}


void create_processes_and_sort(vector<string> class_names, int num_processes, int num_threads) {
  vector<pid_t> child_pids;
  int classSize = class_names.size();
  int classes_per_process = max(class_names.size() / num_processes, 1ul);

  // This code is provided to you to test your sorter, this code does not use any child processes
  // Remove this later on
  //process_classes(class_names, 1);

  // Your implementation goes here, you will need to implement:
  // Splitting up work
  //   - Split up the input vector of classes into num_processes sublists
  //
  //   - Make sure all classes are included, remember integer division rounds down
  pid_t pid;
  int classLeftOver = 0;
  for(int process_index = 0; process_index < num_processes; ++process_index){
    pid = fork();
    //cerr << pid << "pid " << endl;
    if (pid == 0){
      if (process_index == num_processes)
        classLeftOver = classSize % num_processes;
      vector<string>::iterator temp = class_names.begin() + process_index * classes_per_process;
      process_classes(vector<string>(temp, temp + classes_per_process + classLeftOver), num_threads);
      break;
    }
    else{
      child_pids.push_back(pid);
    }
  }
  /*
  if (pid > 0){
    vector<string>::iterator temp = class_names.begin();
    process_classes(vector<string>(temp, temp + classes_per_process), num_threads);
  }
  */
  //int wstatus;
  for (int i = 0; i < num_processes; ++i)//.... loop of the process.
  {
      // wait for the children one at a time
      waitpid(child_pids[i], NULL, 0);

      //int exit_status = WEXITSTATUS(wstatus);
      //cerr << "The child " << i << " exited with status " << exit_status << endl;
  }
  
  //
  // Creating child processes
  //   - Each child process will handle one of the sublists from above via process_classes
  //   
  // Waiting for all child processes to terminate
}


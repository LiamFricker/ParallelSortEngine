#include <vector>
#include <pthread.h>
#include <cstring>
#include <string>
#include <cstdlib>
//#include <iostream>

#include "p1_process.h"
#include "p1_threads.h"

using namespace std;

// This file implements the ParallelMergeSorter class definition found in p1_threads.h
// It is not required to use the defined classes/functions, but it may be helpful




// This struct is used to pass arguments into each thread (inside of thread_init)
// ctx is essentially the "this" keyword, but since we are in a static function, we cannot use "this"
//
// Feel free to modify this struct in any way
struct MergeSortArgs {
  int thread_index;
  ParallelMergeSorter * ctx;

  MergeSortArgs(ParallelMergeSorter * ctx, int thread_index) {
    this->ctx = ctx;
    this->thread_index = thread_index;
  }
};


// Class constructor
ParallelMergeSorter::ParallelMergeSorter(vector<student> &original_list, int num_threads) {
  this->threads = vector<pthread_t>();
  this->sorted_list = vector<student>(original_list);
  this->num_threads = num_threads;
}

// This function will be called by each child process to perform multithreaded sorting
vector<student> ParallelMergeSorter::run_sort() {

  pthread_t threads[num_threads];

  for (int i = 0; i < num_threads; i++) {
    // We have to use the heap for this otherwise args will be destructed in each iteration,
    // and the thread will not have the correct args struct
    MergeSortArgs * args = new MergeSortArgs(this, i);

    /*
     * Uncomment this code for testing sorting without threads
     * 
     * thread_init((void *) args);
     */

    // Your implementation goes here, you will need to implement:
    // Creating worker threads
    //  - Each worker thread will use ParallelMergeSorter::thread_init as its start routine
    //
    //  - Since the args are taken in as a void *, you will need to use
    //  the MergeSortArgs struct to pass multiple parameters (pass a pointer to the struct)
    //
    //  - Don't forget to make sure all threads are done before merging their sorted sublists
    
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_create(&threads[i], &attr, thread_init, static_cast<void*>(args));
  }

  for(int i = 0; i < num_threads; ++i){
    pthread_join(threads[i], NULL);
  }

  // Merge sorted sublists together
  this->merge_threads();

  return this->sorted_list;
}

// Standard merge sort implementation
void ParallelMergeSorter::merge_sort(int lower, int upper) {
  // Your implementation goes here, you will need to implement:
  // Top-down merge sort
  if (lower >= upper)
        return;

  int middle = lower + (upper - lower) / 2;
  merge_sort(lower, middle);
  merge_sort(middle + 1, upper);
  merge(lower, middle, upper);
}

// Standard merge implementation for merge sort
void ParallelMergeSorter::merge(int lower, int middle, int upper) {
  // Your implementation goes here, you will need to implement:
  // Merge for top-down merge sort
  //  - The merge results should go in temporary list, and once the merge is done, the values
  //  from the temporary list should be copied back into this->sorted_list

  int n1 = middle - lower + 1;
  int n2 = upper - middle;

  vector<student> Left;
  Left.reserve(n1);
  vector<student> Right;
  Right.reserve(n2);

  int i = 0, j = 0;

  for (; i < n1; ++i)
      Left[i] = this->sorted_list[lower + i];
  for (; j < n2; ++j)
      Right[j] = this->sorted_list[middle + 1 + j];

  i = 0, j = 0;
  int k = lower;

  while (i < n1 && j < n2) {
      if (Left[i].grade >= Right[j].grade) {
          this->sorted_list[k] = Left[i];
          ++i;
      }
      else {
          this->sorted_list[k] = Right[j];
          ++j;
      }
      ++k;
  }

  while (i < n1) {
      this->sorted_list[k] = Left[i];
      ++i;
      ++k;
  }

  while (j < n2) {
      this->sorted_list[k] = Right[j];
      ++j;
      ++k;
  }
}

// This function will be used to merge the resulting sorted sublists together
void ParallelMergeSorter::merge_threads() {
  // Your implementation goes here, you will need to implement:
  // Merging the sorted sublists together
  //  - Each worker thread only sorts a subset of the entire list, therefore once all
  //  worker threads are done, we are left with multiple sorted sublists which then need to
  //  be merged once again to result in one total sorted list
  int list_max = this->sorted_list.size();
  int work_per_thread = list_max / this->num_threads;
  int list_extra = list_max % num_threads;
  
  recursive_merge(0, num_threads, work_per_thread, list_extra);
  //cerr << endl << endl;
}

void ParallelMergeSorter::recursive_merge(int lower_thread, int upper_thread, int work_per_thread, int list_extra) {
  if (upper_thread <= lower_thread+1)
    return;
  int middle = lower_thread + (upper_thread - lower_thread+1) / 2;
  //if (list_extra == 0)	
  	//cerr << "First: \n";
  recursive_merge(lower_thread, middle, work_per_thread, 0);
  //if (list_extra == 0)	
  	//cerr << "Second: \n";
  recursive_merge(middle, upper_thread, work_per_thread, list_extra);
  //cerr << lower_thread << middle << upper_thread << endl;
  merge(lower_thread*work_per_thread, (middle*work_per_thread)-1, upper_thread*work_per_thread+list_extra-1);
}

// This function is the start routine for the created threads, it should perform merge sort on its assigned sublist
// Since this function is static (pthread_create must take a static function), we cannot access "this" and must use ctx instead
void * ParallelMergeSorter::thread_init(void * args) {
  MergeSortArgs * sort_args = (MergeSortArgs *) args;
  int thread_index = sort_args->thread_index;
  ParallelMergeSorter * ctx = sort_args->ctx;

  int listSize = ctx->sorted_list.size();
  int work_per_thread = listSize / ctx->num_threads;

  // Your implementation goes here, you will need to implement:
  // Getting the sublist to sort based on the thread index
  //  - The lower bound is thread_index * work_per_thread, the upper bound is (thread_index + 1) * work_per_thread
  //
  //  - The range of merge sort is typically [lower, upper), lower inclusive, upper exclusive
  //
  //  - Remember to make sure all elements are included in the sort, integer division rounds down
  //
  int listLeftOver = 0;
  if (thread_index == ctx->num_threads-1)
    listLeftOver = listSize % ctx->num_threads;
  //cerr << listSize << endl;
  //cerr << listLeftOver << endl;

  // Running merge sort
  //  - The provided functions assume a top-down implementation
  //
  //  - Many implementations of merge sort are online, feel free to refer to them (wikipedia is good)
  //
  //  - It may make sense to equivalate this function as the non recursive "helper function" that merge sort normally has
  ctx->merge_sort(thread_index * work_per_thread, (thread_index + 1) * work_per_thread + listLeftOver-1);

  // Free the heap allocation
  delete sort_args;

  pthread_exit(NULL);

  return NULL;
}


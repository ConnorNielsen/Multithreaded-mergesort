#include <stdlib.h>
#include <stdio.h>
#include <sys/time.h> /* for gettimeofday system call */
#include "harness/unity.h"
#include "../src/lab.h"

#ifndef TEST
  #define main main_test
#endif

void setUp(void) {
  printf("Setting up tests...\n");
}

void tearDown(void) {
  printf("Tearing down tests...\n");
}

void test_insertsort(void) {
  int array[] = {2,1};
  mergesort_s(array, 0, 1);
  TEST_ASSERT_EQUAL(1,array[0]);
  TEST_ASSERT_EQUAL(2,array[1]);

  mergesort_s(array, 0, 1);
  TEST_ASSERT_EQUAL(1,array[0]);
  TEST_ASSERT_EQUAL(2,array[1]);
}

void test_mergesort_s(void) {
  int array[] = {0,1,-1};

  mergesort_s(array, 0, 2);
  TEST_ASSERT_EQUAL(-1,array[0]);
  TEST_ASSERT_EQUAL(0,array[1]);
  TEST_ASSERT_EQUAL(1,array[2]);

  mergesort_s(array, 0, 2);
  TEST_ASSERT_EQUAL(-1,array[0]);
  TEST_ASSERT_EQUAL(0,array[1]);
  TEST_ASSERT_EQUAL(1,array[2]);
}

void test_merge_s(void) {
  int array[] = {0,1,-1};
  merge_s(array, 0,1,2);
  TEST_ASSERT_EQUAL(-1, array[0]);
  TEST_ASSERT_EQUAL(0, array[1]);
  TEST_ASSERT_EQUAL(1, array[2]);
}

void test_mergesort_mt(void) {
  int array[] = {0,1,-1,-2,2,1,100,-100};

  mergesort_mt(array, 8, 4);
  TEST_ASSERT_EQUAL(-100,array[0]);
  TEST_ASSERT_EQUAL(-2,array[1]);
  TEST_ASSERT_EQUAL(-1,array[2]);
  TEST_ASSERT_EQUAL(0,array[3]);
  TEST_ASSERT_EQUAL(1,array[4]);
  TEST_ASSERT_EQUAL(1,array[5]);
  TEST_ASSERT_EQUAL(2,array[6]);
  TEST_ASSERT_EQUAL(100,array[7]);

  mergesort_mt(array, 8, 4);
  TEST_ASSERT_EQUAL(-100,array[0]);
  TEST_ASSERT_EQUAL(-2,array[1]);
  TEST_ASSERT_EQUAL(-1,array[2]);
  TEST_ASSERT_EQUAL(0,array[3]);
  TEST_ASSERT_EQUAL(1,array[4]);
  TEST_ASSERT_EQUAL(1,array[5]);
  TEST_ASSERT_EQUAL(2,array[6]);
  TEST_ASSERT_EQUAL(100,array[7]);
}

void test_getMilliSeconds(void) {
  // Test that the getMilliSeconds function returns a similar time to my current time.
  struct timeval now;
  gettimeofday(&now, (struct timezone *)0);
  double curr_time = (double)now.tv_sec * 1000.0 + (double)now.tv_usec / 1000.0;

  double time_now = getMilliSeconds();
  int time_resolution = 5; // I don't care about high resolution accuracy. Just that the time is close.

  TEST_ASSERT_LESS_OR_EQUAL(time_resolution, (time_now - curr_time));

}

void test_myMain(void) {
  int argc = 3;
  char *argv[] = {"myapp", "10000", "2"};
  char *bad_argv[] = {"myapp", "0", "2"};

  int success = myMain(2, argv);
  TEST_ASSERT_EQUAL(1, success);

  success = myMain(3, bad_argv);
  TEST_ASSERT_EQUAL(1, success);

  for (int i = 0; i < 100; i++) {
    success = myMain(argc, argv);
    TEST_ASSERT_EQUAL(0, success);
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_insertsort);
  RUN_TEST(test_mergesort_s);
  RUN_TEST(test_merge_s);
  RUN_TEST(test_mergesort_mt);
  RUN_TEST(test_getMilliSeconds);
  RUN_TEST(test_myMain);
  return UNITY_END();
}
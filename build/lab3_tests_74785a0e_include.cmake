if(EXISTS "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests")
  if(NOT EXISTS "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_tests.cmake" OR
     NOT "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_tests.cmake" IS_NEWER_THAN "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests" OR
     NOT "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_tests.cmake" IS_NEWER_THAN "${CMAKE_CURRENT_LIST_FILE}")
    include("/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_discovery.cmake")
  endif()
endif()
if(EXISTS "/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_tests.cmake")
  include("/Users/marat/Desktop/Uni_lab_works/3rd semester/Labs/lab3/build/lab3_tests_74785a0e_tests.cmake")
else()
  add_test(lab3_tests_NOT_BUILT lab3_tests_NOT_BUILT)
endif()

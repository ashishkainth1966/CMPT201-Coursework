cmake_minimum_required(VERSION 3.22)

project(
  NetworkExcersise
  VERSION 1.0
  DESCRIPTION "This is for lab9."
  LANGUAGES C)

#add_compile_options(-fsanitize=thread -g -O1)
#add_link_options(-fsanitize=thread -g -O1)

add_compile_options(-fsanitize=address -g -O1)
add_link_options(-fsanitize=address -g -O1)

add_compile_options(-pthread)
add_link_options(-pthread)

add_executable(server server.c)
add_executable(client client.c)

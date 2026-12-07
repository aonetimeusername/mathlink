cmake_minimum_required(VERSION 3.15)
project(MathLink C)
include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)
add_executable(mathlink main.c font.c tasks.c phrases.c)
target_compile_options(mathlink PRIVATE -Wall -Wextra -Os)
target_link_libraries(mathlink Gint::Gint)
generate_g3a(TARGET mathlink OUTPUT "MATHLINK.g3a" NAME "MathLink"
  ICONS icon-uns.png icon-sel.png)

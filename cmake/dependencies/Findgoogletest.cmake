include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2
  GIT_SHALLOW TRUE)

# For Windows: Prevent overriding the parent project's compiler/linker settings.
set(gtest_force_shared_crt
    ON
    CACHE BOOL "" FORCE)

# Don't drag gtest's headers/libs/cmake configs into our install tree.
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

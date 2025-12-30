target_name := "icing"
test_target_name := target_name + "_test"
bench_target_name := target_name + "_bench"
build_dir := "build"
debug_dir := build_dir + "/Debug"
release_dir := build_dir + "/RelWithDebInfo"
debugger := "lldb"

alias b := build
alias t := test
alias bm := benchmark
alias dt := debug-test
alias br := build-release

default: build

build:
    conan install . \
      -s build_type=Debug \
      -s compiler.cppstd=23 \
      -c tools.cmake.cmaketoolchain:generator=Ninja \
      --build=missing \
      --output-folder=.
    cmake --preset conan-debug
    cmake --build --preset conan-debug

build-release:
    conan install . \
      -s build_type=RelWithDebInfo \
      -s compiler.cppstd=23 \
      -c tools.cmake.cmaketoolchain:generator=Ninja \
      --build=missing \
      --output-folder=.
    cmake --preset conan-relwithdebinfo
    cmake --build --preset conan-relwithdebinfo

test: build
    ctest --test-dir {{debug_dir}} --output-on-failure

benchmark: build-release
    {{release_dir}}/{{bench_target_name}}

tidy:
    echo "formatting..."
    find include test bench -type f \( -name '*.cpp' -o -name '*.hpp' \) \
        -exec clang-format -i {} +

    conan install . -s build_type=Debug --build=missing --output-folder=.
    cmake -S . -B {{debug_dir}} -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

    echo "analyzing..."
    clang-tidy \
        $(find include test bench -type f -name '*.cpp') \
        -p {{debug_dir}}

debug-test: build
    {{debugger}} {{debug_dir}}/{{test_target_name}}

.PHONY: build run tests clean

rebuild: clean
	cmake -S . -B build
	cmake --build build

build:
	cmake -S . -B build
	cmake --build build

run:
	open build/lab3.app

clean:
	rm -rf build

tests:
	ctest --test-dir build --output-on-failure

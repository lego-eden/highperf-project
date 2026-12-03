ALL=build/ compile_commands.json

.SUFFIXES:
.PHONY: clean all

.PHONY: a2 c2

# a2: build/src/EDAN35/EDAN35_Assignment2
# 	@echo "running assignment 2..."
# 	build/src/EDAN35/EDAN35_Assignment2
#
# build/src/EDAN35/EDAN35_Assignment2: | build/
# 	@echo "compiling assignment 2..."
# 	cmake --build build --target EDAN35_Assignment2

# c2: build/src/EDAN35/EDAN35_Assignment2

build/: src/
	cmake -G "Ninja" -B build -DCMAKE_CXX_FLAGS="-std=gnu++20"

compile_commands.json: | build/
	ln -s build/compile_commands.json .

all: $(ALL)

clean:
	rm -rf $(ALL) dependencies/

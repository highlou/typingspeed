# Created 2022-03-18

src := $(wildcard *.cc */*.cc)
obj := $(patsubst %.cc, %.o, $(src))
lib := -lSDL2
flags := -std=c++17 -Wall -Wextra -Wshadow -pedantic -ggdb3 -fsanitize=leak -fno-diagnostics-show-caret # -DDO_MUSIC
out := game

all: $(obj)
	c++ $(obj) -o $(out) $(lib) $(flags)

$(obj): %.o : %.cc
	c++ -c $(patsubst %.o, %.cc, $@) -o $@ $(flags)

clean:
	rm -f $(obj) $(out)

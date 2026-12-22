CC=g++
CFLAGS=-c -Wall
LDFLAGS=
SOURCES=main.cpp render.cpp robot.cpp map.cpp unit.cpp factory.cpp \
          ability.cpp status.cpp item.cpp levelgen.cpp menu.cpp save.cpp \
          input.cpp input_config.cpp
OBJECTS=$(SOURCES:.cpp=.o)
EXECUTABLE=game

all: $(SOURCES) $(EXECUTABLE)
	
$(EXECUTABLE): $(OBJECTS) 
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

.cpp.o:
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f *.o
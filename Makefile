# CC3K-Villain Makefile
# Uses MinGW/GCC to build the olcPixelGameEngine project

CXX = g++
CXXFLAGS = -O3 -Wall -std=c++20
LIBS = -luser32 -lgdi32 -lopengl32 -lgdiplus -lShlwapi -ldwmapi -static-libgcc -static-libstdc++

SRCS = main.cpp Floor.cpp GameManager.cpp Enemy.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = cc3k.exe

# Smart cleanup: Force use of cmd /C for 'del' as it is a shell builtin
ifeq ($(OS),Windows_NT)
    RM = cmd /C del /f /q
else
    RM = rm -f
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LIBS)
	-$(RM) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	-$(RM) $(OBJS) $(TARGET)

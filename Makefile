E = g++
EFLAG = -std=c++20 \
        -stdlib=libc++ \
        -Imodules \
        -Iapp \
        -MMD -MP

SOURCE = \
main.cpp \
app/mail.cpp

APP = echomail

OBJECTS = $(SOURCE:.cpp=.o)
DEPS    = $(SOURCE:.cpp=.d)

-include $(DEPS)

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
  EFLAG += -I/opt/homebrew/Cellar/jsoncpp/1.9.6/include -I/usr/include
  LDFLAGS = -L/opt/homebrew/Cellar/jsoncpp/1.9.6/lib \
            -L/opt/homebrew/opt/curl/lib \
            -ljsoncpp -lcurl
else ifeq ($(UNAME_S),Linux)
  EFLAG += -I/usr/include/jsoncpp
  LDFLAGS = -ljsoncpp -lcurl
endif

all:
	@echo "Please wait, while the program is being compiled..."
	@$(E) $(EFLAG) $(SOURCE) -o $(APP) $(LDFLAGS)

clean:
	@echo "Cleaning and removing previous build..."
	rm -f $(APP) $(OBJECTS) $(DEPS)
E = g++
EFLAG = -std=c++20 \
        -stdlib=libc++ \
        -Imodules \
        -Iapp \
        -MMD -MP

SOURCE = \
main.cpp \
app/MailManager.cpp \
app/MailSystem.cpp

APP = echomail

OBJECTS = $(SOURCE:.cpp=.o)
DEPS    = $(SOURCE:.cpp=.d)

-include $(DEPS)

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
  POCO_PREFIX   = /opt/homebrew/opt/poco
  OPENSSL_PREFIX = /opt/homebrew/opt/openssl@3

  EFLAG += -I/opt/homebrew/Cellar/jsoncpp/1.9.6/include \
           -I/usr/include \
           -I$(POCO_PREFIX)/include \
           -I$(OPENSSL_PREFIX)/include

  LDFLAGS = -L/opt/homebrew/Cellar/jsoncpp/1.9.6/lib \
            -L/opt/homebrew/opt/curl/lib \
            -L$(POCO_PREFIX)/lib \
            -L$(OPENSSL_PREFIX)/lib \
            -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation \
            -lssl -lcrypto

else ifeq ($(UNAME_S),Linux)
  EFLAG += -I/usr/include/jsoncpp
  LDFLAGS = -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation
endif

all:
	@echo "Please wait, while the program is being compiled..."
	@$(E) $(EFLAG) $(SOURCE) -o $(APP) $(LDFLAGS)

clean:
	@echo "Cleaning and removing previous build..."
	rm -f $(APP) $(OBJECTS) $(DEPS)
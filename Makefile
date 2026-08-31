E      = g++
EFLAG  = -std=c++20 \
         -stdlib=libc++ \
         -Imodules \
         -Iapp \
         -Isecurity \

SOURCE = \
main.cpp \
app/MailManager.cpp \
app/MailSystem.cpp

APP     = echomail
OBJECTS = $(SOURCE:.cpp=.o)
DEPS    = $(SOURCE:.cpp=.d)

-include $(DEPS)

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
  UNAME_M := $(shell uname -m)

  ifeq ($(UNAME_M),arm64)
    HOMEBREW_PREFIX = /opt/homebrew
  else
    HOMEBREW_PREFIX = /usr/local
  endif

  BREW := $(shell which brew 2>/dev/null)
  ifndef BREW
    $(error Homebrew not found. Please install it from https://brew.sh)
  endif

  POCO_PREFIX    = $(HOMEBREW_PREFIX)/opt/poco
  OPENSSL_PREFIX = $(HOMEBREW_PREFIX)/opt/openssl@3
  JSONCPP_PREFIX = $(shell brew --prefix jsoncpp)
  CURL_PREFIX    = $(shell brew --prefix curl)

  EFLAG += -I$(JSONCPP_PREFIX)/include \
           -I$(POCO_PREFIX)/include \
           -I$(OPENSSL_PREFIX)/include

  LDFLAGS = -L$(JSONCPP_PREFIX)/lib \
            -L$(CURL_PREFIX)/lib \
            -L$(POCO_PREFIX)/lib \
            -L$(OPENSSL_PREFIX)/lib \
            -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation \
            -lssl -lcrypto \
            -framework Security \
            -framework CoreFoundation

else ifeq ($(UNAME_S),Linux)
  EFLAG  = -std=c++20 \
           -Imodules \
           -Iapp \
           -Isecurity \
           -I/usr/include/jsoncpp

  LDFLAGS = -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation
endif

all:
	@clear
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║       ECHO MAIL | BUILD STARTED       ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  PLATFORM : $(UNAME_S)                "
	@echo "  ║  ARCH     : $(shell uname -m)          "
	@echo "  ║  COMPILER : $(E)                       "
	@echo "  ║  TARGET   : $(APP)                     "
	@echo "  ║  SOURCES  : $(words $(SOURCE)) FILE(S) "
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  COMPILING, PLEASE WAIT...            ║"
	@echo "  ╚═══════════════════════════════════════╝"
	@echo ""
	@$(E) $(EFLAG) $(SOURCE) -o $(APP) $(LDFLAGS) && \
	echo "" && \
	echo "  ╔═══════════════════════════════════════╗" && \
	echo "  ║           BUILD SUCCESSFUL            ║" && \
	echo "  ╚═══════════════════════════════════════╝" && \
	echo "" || \
	( \
	echo "" && \
	echo "  ╔═══════════════════════════════════════╗" && \
	echo "  ║              BUILD FAILED             ║" && \
	echo "  ╚═══════════════════════════════════════╝" && \
	echo "" \
	)

clean:
	@clear
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║       ECHO MAIL | CLEANING BUILD      ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  REMOVING : $(APP)                    ║"
	@echo "  ║  REMOVING : OBJECT FILES              ║"
	@echo "  ║  REMOVING : DEPENDENCY FILES          ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  CLEAN COMPLETE                       ║"
	@echo "  ╚═══════════════════════════════════════╝"
	@echo ""
	@rm -f $(APP) $(OBJECTS) $(DEPS)
	@rm -rf app/*.o app/*.d *.d *.o
	@rm -rf security/*.o security/*.d
	@rm -rf modules/*.o modules/*.d

.PHONY: all clean
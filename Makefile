E = g++
EFLAG = -std=c++20 \
        -stdlib=libc++ \
        -Imodules \
        -Iapp \
        -Isecurity

SOURCE = \
main.cpp \
app/MailManager.cpp \
app/MailSystem.cpp

OBJECTS = $(SOURCE:.cpp=.o)
DEPS = $(SOURCE:.cpp=.d)

UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

ifeq ($(MSYSTEM),CLANGARM64)
  PLATFORM = Windows ARM64
  E = clang++
  APP = echomail.exe
  EFLAG = -std=c++20 \
          -stdlib=libc++ \
          -Imodules \
          -Iapp \
          -Isecurity \
          -I/clangarm64/include
  LDFLAGS = -L/clangarm64/lib \
            -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation \
            -lssl -lcrypto \
            -lws2_32 -lbcrypt -lcrypt32
  DLL_PREFIX = /clangarm64/bin

else ifeq ($(MSYSTEM),CLANG64)
  PLATFORM = Windows x64
  E = clang++
  APP = echomail.exe
  EFLAG = -std=c++20 \
          -stdlib=libc++ \
          -Imodules \
          -Iapp \
          -Isecurity \
          -I/clang64/include
  LDFLAGS = -L/clang64/lib \
            -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation \
            -lssl -lcrypto \
            -lws2_32 -lbcrypt -lcrypt32
  DLL_PREFIX = /clang64/bin

else ifeq ($(MSYSTEM),UCRT64)
  PLATFORM = Windows x64
  E = g++
  APP = echomail.exe
  EFLAG = -std=c++20 \
          -Imodules \
          -Iapp \
          -Isecurity \
          -I/ucrt64/include
  LDFLAGS = -L/ucrt64/lib \
            -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation \
            -lssl -lcrypto \
            -lws2_32 -lbcrypt -lcrypt32
  DLL_PREFIX = /ucrt64/bin

else ifeq ($(UNAME_S),Darwin)
  PLATFORM = macOS
  APP = echomail

  ifeq ($(UNAME_M),arm64)
    HOMEBREW_PREFIX = /opt/homebrew
  else
    HOMEBREW_PREFIX = /usr/local
  endif

  BREW := $(shell which brew 2>/dev/null)
  ifndef BREW
    $(error Homebrew not found. Please install it from https://brew.sh)
  endif

  POCO_PREFIX = $(HOMEBREW_PREFIX)/opt/poco
  OPENSSL_PREFIX = $(HOMEBREW_PREFIX)/opt/openssl@3
  JSONCPP_PREFIX = $(shell brew --prefix jsoncpp)
  CURL_PREFIX = $(shell brew --prefix curl)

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
  PLATFORM = Linux
  APP = echomail
  EFLAG = -std=c++20 \
          -Imodules \
          -Iapp \
          -Isecurity \
          -I/usr/include/jsoncpp

  LDFLAGS = -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation

else
  $(error Unsupported platform or MSYS2 environment)
endif

-include $(DEPS)

.PHONY: all clean

all:
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║       ECHO MAIL | BUILD STARTED       ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  PLATFORM : $(PLATFORM)"
	@echo "  ║  ARCH     : $(UNAME_M)"
	@echo "  ║  COMPILER : $(E)"
	@echo "  ║  TARGET   : $(APP)"
	@echo "  ║  SOURCES  : $(words $(SOURCE)) FILE(S)"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  COMPILING, PLEASE WAIT...            ║"
	@echo "  ╚═══════════════════════════════════════╝"
	@echo ""
	@$(E) $(EFLAG) $(SOURCE) -o "$(APP)" $(LDFLAGS)
ifneq ($(DLL_PREFIX),)
	@set -e; \
	mkdir -p "dist/echomail"; \
	cp "$(APP)" "dist/echomail/"; \
	ldd "$(APP)" | awk 'index($$0, "=> $(DLL_PREFIX)/") {print $$3}' | sort -u | \
	while read -r dll; do cp "$$dll" "dist/echomail/"; done
endif
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║           BUILD SUCCESSFUL            ║"
	@echo "  ╚═══════════════════════════════════════╝"
	@echo ""

clean:
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║       ECHO MAIL | CLEANING BUILD      ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  REMOVING : $(APP)"
	@echo "  ║  REMOVING : OBJECT FILES"
	@echo "  ║  REMOVING : DEPENDENCY FILES"
	@echo "  ╠═══════════════════════════════════════╣"
	@rm -f "$(APP)" $(OBJECTS) $(DEPS)
	@rm -f app/*.o app/*.d *.o *.d
	@rm -f security/*.o security/*.d
	@rm -f modules/*.o modules/*.d
	@rm -rf dist
	@echo "  ║  CLEAN COMPLETE                       ║"
	@echo "  ╚═══════════════════════════════════════╝"
	@echo ""

.PHONY: all clean
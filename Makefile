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
  POCO_PREFIX    = /opt/homebrew/opt/poco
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
            -lssl -lcrypto \
            -framework Security \
            -framework CoreFoundation

else ifeq ($(UNAME_S),Linux)
  EFLAG  += -I/usr/include/jsoncpp
  LDFLAGS = -ljsoncpp -lcurl \
            -lPocoNet -lPocoNetSSL -lPocoFoundation
endif

all:
	@clear
	@echo ""
	@echo "  ╔═══════════════════════════════════════╗"
	@echo "  ║       ECHO MAIL | BUILD STARTED       ║"
	@echo "  ╠═══════════════════════════════════════╣"
	@echo "  ║  PLATFORM : $(UNAME_S)"
	@echo "  ║  COMPILER : $(E)"
	@echo "  ║  TARGET   : $(APP)"
	@echo "  ║  SOURCES  : $(words $(SOURCE)) FILE(S)"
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
	@strip $(APP) $(OBJECTS) $(DEPS) | xargs rm -f
	@rm -f $(APP) $(OBJECTS) $(DEPS)
	@rm -rf app/*.o app/*.d *.d *.o
	@rm -rf security/*.o security/*.d
	@rm -rf modules/*.o modules/*.d
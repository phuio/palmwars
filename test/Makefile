CFLAGS := -O2 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
selfplay: selfplay.c ../Src/PalmwarsAI.c ../Src/PalmwarsAI.h ../Src/PalmwarsAITables.h
	$(CC) $(CFLAGS) -o $@ selfplay.c -lm
run: selfplay
	./selfplay 10 1 3

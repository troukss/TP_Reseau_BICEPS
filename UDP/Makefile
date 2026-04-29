all : servudp cliudp clibeuip servbeuip biceps

cliudp : cliudp.c
	cc -Wall -o cliudp cliudp.c

servudp : servudp.c
	cc -Wall -o servudp servudp.c

clibeuip : clibeuip.c
	cc -Wall -o clibeuip clibeuip.c

servbeuip : servbeuip.c
	cc -Wall -DTRACE -o servbeuip servbeuip.c

creme.o : creme.c creme.h
	cc -Wall -c creme.c

biceps.o : biceps.c creme.h
	cc -Wall -c biceps.c

biceps : biceps.o creme.o
	cc -Wall -o biceps biceps.o creme.o

clean :
	rm -f cliudp servudp servbeuip clibeuip biceps *.o
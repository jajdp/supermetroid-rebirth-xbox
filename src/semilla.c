// The program inside the "seed" package (tools\empaquetar.ps1 -Semilla). It has nothing to do: it is there so that the
// console knows the app.
//
// The first installation of an app goes through D:\DevelopmentFiles, a part of the console of only 5 GB that everything you
// install shares. With it almost full, the console answers that there is not enough space on the disk, however much is free
// elsewhere. The updates of an app it already knows go somewhere else. So the seed goes in first, with the same identity and
// a lower version, and the real package is then an update.
int __stdcall wWinMain(void *a, void *b, void *c, int d) {
	return 0;
}

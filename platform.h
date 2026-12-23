#pragma once
// Cross-platform shim so internalSpac builds on Windows (MSVC) and macOS/Linux.
// On Windows this just pulls in the real headers; elsewhere it provides
// equivalents for the handful of Win32 / conio calls the game uses.

#ifdef _WIN32

#include <Windows.h>
#include <conio.h>
#include <cstdlib>
#include <iostream>

inline void clearScreen() { system("CLS"); }
inline void putSym(int c) { std::cout << char(c); }
inline void useGameFolder() {} // Visual Studio / Explorer already start in the right folder
inline void fitWindow(int, int) {} // Windows console is left at its own size

#else // ---------------------------------------------------------------- POSIX

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#ifdef __APPLE__
#include <climits>
#include <mach-o/dyld.h>
#endif

typedef void* HANDLE;
#define STD_OUTPUT_HANDLE ((unsigned long)-11)
#define SND_ASYNC 0x0001
#define TEXT(s) s

inline HANDLE GetStdHandle(unsigned long) { return nullptr; }

// Maps the Windows console colour attribute (low 4 bits = foreground) to ANSI.
inline int SetConsoleTextAttribute(HANDLE, int attr)
{
	static const int ansi[8] = { 30, 34, 32, 36, 31, 35, 33, 37 }; // BGR order -> ANSI
	int fg = attr & 0x0F;
	if (fg == 7) {
		std::cout << "\033[0m";
	} else {
		std::cout << "\033[" << ((fg & 8) ? 1 : 0) << ";" << ansi[fg & 7] << "m";
	}
	std::cout.flush();
	return 1;
}

// Reads one key without waiting for Enter and without echo.
inline int _getch()
{
	std::cout.flush();
	termios oldt, newt;
	tcgetattr(STDIN_FILENO, &oldt);
	newt = oldt;
	newt.c_lflag &= ~(ICANON | ECHO);
	tcsetattr(STDIN_FILENO, TCSANOW, &newt);
	int ch = getchar();
	tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
	return ch;
}

inline void Sleep(unsigned long ms) { usleep((useconds_t)ms * 1000); }

// No tone generator on macOS terminals: wait the same duration so pacing matches.
inline int Beep(unsigned long, unsigned long ms) { Sleep(ms); return 1; }

// Plays a .wav with afplay in the background if the file exists; silent otherwise.
inline int PlaySound(const char* file, void*, unsigned long)
{
	struct stat st;
	if (!file || stat(file, &st) != 0) return 0;
	std::string cmd = std::string("afplay '") + file + "' >/dev/null 2>&1 &";
	return system(cmd.c_str()) == 0;
}

// Finder starts double-clicked programs in the home folder, so switch to the
// folder the game is in; otherwise load*.txt, saves and sounds are not found.
inline void useGameFolder()
{
	std::string path;
#ifdef __APPLE__
	char raw[PATH_MAX];
	uint32_t size = sizeof(raw);
	if (_NSGetExecutablePath(raw, &size) != 0) return;
	path = raw;
#else
	char raw[4096];
	ssize_t len = readlink("/proc/self/exe", raw, sizeof(raw));
	if (len <= 0) return;
	path.assign(raw, len);
#endif
	if (char* real = realpath(path.c_str(), nullptr)) {
		path = real;
		free(real);
	}
	size_t slash = path.rfind('/');
	if (slash == std::string::npos || chdir(path.substr(0, slash + 1).c_str()) != 0)
		std::cerr << "Could not switch to the game folder" << std::endl;
}

// Grows the terminal window to at least cols x rows. Never shrinks a window
// that is already big enough. Terminals that don't support this ignore it.
inline void fitWindow(int cols, int rows)
{
	winsize now;
	if (!isatty(STDOUT_FILENO) || ioctl(STDOUT_FILENO, TIOCGWINSZ, &now) != 0) return;
	if (now.ws_col >= cols && now.ws_row >= rows) return;
	if (now.ws_col > cols) cols = now.ws_col;
	if (now.ws_row > rows) rows = now.ws_row;
	std::cout << "\033[8;" << rows << ";" << cols << "t" << std::flush;
	Sleep(100); // give the window a moment to resize before drawing
}

inline void clearScreen() { std::cout << "\033[2J\033[H" << std::flush; }

// The game draws with Windows code page 437 characters; translate the ones it
// uses to UTF-8 so they render in a macOS terminal.
inline void putSym(int c)
{
	switch (c & 0xFF) {
	case 176: std::cout << "░"; break; // light shade
	case 177: std::cout << "▒"; break; // medium shade
	case 178: std::cout << "▓"; break; // dark shade
	case 196: std::cout << "─"; break; // horizontal line
	case 205: std::cout << "═"; break; // double horizontal
	case 206: std::cout << "╬"; break; // double cross
	case 219: std::cout << "█"; break; // full block
	default:
		if ((c & 0xFF) < 128) std::cout << char(c);
		else std::cout << '?';
	}
}

#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <iostream>

static DWORD send(DWORD &err, HANDLE wr, const char *b, DWORD k)
{
	DWORD r = 0, h = 0;
	while (r < k)
	{
		if (!WriteFile(wr, b + r, k - r, &h, nullptr))
		{
			err = GetLastError();
			break;
		}

		if (h == 0)
		{
			err = ERROR_BROKEN_PIPE;
			break;
		}

		r += h;
	}

	return r;
}

static DWORD recv(DWORD &err, HANDLE rd, char *b, DWORD k)
{
	DWORD r = 0, h = 0;
	while (r < k)
	{
		if (!ReadFile(rd, b + r, k - r, &h, nullptr))
		{
			err = GetLastError();
			break;
		}

		if (h == 0)
		{
			break;
		}

		r += h;
	}

	return r;
}

const char msg[256] = "Hello, pipes on Windows!\n";

int main(int argc, char **argv)
{
	if (argc > 1)
	{
		HANDLE rd = reinterpret_cast<HANDLE>(std::stoull(argv[1]));
		char buf[256] = {};
		DWORD err = 0;
		DWORD got = recv(err, rd, buf, 255);
		CloseHandle(rd);
		if (got == 0)
		{
			std::cerr << "recv function failed: " << err << '\n';
			return 1;
		}
		buf[got] = '\0';
		std::printf("%s", buf);
		return 0;
	}

	SECURITY_ATTRIBUTES sa{};
	sa.nLength = sizeof(sa);
	sa.bInheritHandle = TRUE;

	HANDLE read = nullptr, write = nullptr;
	if (!CreatePipe(&read, &write, &sa, 0))
	{
		std::cerr << "CreatePipe failed: " << GetLastError() << '\n';
		return 1;
	}

	SetHandleInformation(write, HANDLE_FLAG_INHERIT, 0);

	std::string cmd = "\"" + std::string(argv[0]) + "\" " + std::to_string(reinterpret_cast<DWORD_PTR>(read));

	STARTUPINFOA si{};
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi{};

	if (!CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, TRUE, NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si, &pi))
	{
		std::cerr << "CreateProcess failed: " << GetLastError() << '\n';
		CloseHandle(read);
		CloseHandle(write);
		return 1;
	}

	CloseHandle(read);

	DWORD err = 0;
	DWORD sent = send(err, write, msg, 255);
	if (sent != 255)
	{
		std::cerr << "send failed: " << err << '\n';
	}

	CloseHandle(write);

	DWORD wait_res = WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD exit_code = 0;
	if (wait_res != WAIT_OBJECT_0)
	{
		std::cerr << "WaitForSingleObject failed\n";
	}
	else if (!GetExitCodeProcess(pi.hProcess, &exit_code))
	{
		std::cerr << "GetExitCodeProcess failed: " << GetLastError() << '\n';
	}
	else
	{
		std::cerr << "Exit code: " << exit_code << '\n';
	}

	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return 0;
}
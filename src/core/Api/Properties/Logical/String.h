#pragma once
#include <cstring>
#include <stdlib.h>

class String
{
public:
	String() {}
	String(const char* str)
	{
		set(str);
	}

	~String()
	{
		if (buffer != nullptr)
		{
			free(buffer);
			buffer = nullptr;
		}
	}

	void set(const char* str)
	{
		if (str == nullptr) return;

		length = strlen(str);
		// RG fix: the AnsiString header of newer Delphi is 12 bytes: code page, char size, ref count, length.
		// Ref count -1 = constant string, the game never tries to free it with its memory manager.
		buffer = (char*)malloc(length + 0x0C + 1);

		if (buffer == nullptr) return;

		*(unsigned short*)(buffer + 0x00) = 1252;
		*(unsigned short*)(buffer + 0x02) = 1;
		*(int*)(buffer + 0x04) = -1;
		*(int*)(buffer + 0x08) = (int)length;
		memcpy(buffer + 0x0C, str, length);
		buffer[length + 0x0C] = '\0';
	}

	char* get() const { return buffer == nullptr ? nullptr : (char*)buffer + 0x0C; }
	size_t size() const { return buffer == nullptr ? 0 : length; }

private:
	size_t length{ 0 };
	char* buffer{ nullptr };  // -0x08 : refCounting ; -0x04 : size ; 0x00 : buffer
};

class WString
{
public:
	WString(){}
	WString(const wchar_t* str)
	{
		set(str);
	}

	void set(const wchar_t* str)
	{
		if (str == nullptr) return;

		length = wcslen(str) * 2;
		buffer = (wchar_t*)malloc(length + 0x08 + 1);

		if (buffer == nullptr) return;

		*(size_t*)((char*)buffer + 0x00) = 1;
		*(size_t*)((char*)buffer + 0x04) = length;
		memcpy((char*)buffer + 0x08, str, length);
		*(wchar_t*)((char*)buffer + length + 0x08) = L'\0';
	}

	wchar_t* get() const { return buffer == nullptr ? nullptr : (wchar_t*)((char*)buffer + 0x08); }
	size_t size() const { return buffer == nullptr ? 0 : length; }

private:
	size_t length{ 0 };
	wchar_t* buffer{ nullptr }; // -0x08 : refCounting ; -0x04 : size ; 0x00 : buffer
};

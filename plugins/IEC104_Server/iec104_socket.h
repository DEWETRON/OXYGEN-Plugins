#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <WinSock2.h>
#include <WS2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace iec104_socket
{
#if defined(_WIN32)
    using Handle = SOCKET;
    inline constexpr Handle INVALID_HANDLE = INVALID_SOCKET;
#else
    using Handle = int;
    inline constexpr Handle INVALID_HANDLE = -1;
#endif

    inline bool initialize()
    {
#if defined(_WIN32)
        static std::once_flag init_once;
        static bool initialized = false;
        std::call_once(init_once, []
            {
                WSADATA data{};
                initialized = WSAStartup(MAKEWORD(2, 2), &data) == 0;
            });
        return initialized;
#else
        return true;
#endif
    }

    inline Handle create()
    {
        return ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    }

    inline bool setNonBlocking(Handle socket)
    {
#if defined(_WIN32)
        u_long enabled = 1;
        return ioctlsocket(socket, FIONBIO, &enabled) == 0;
#else
        const int flags = fcntl(socket, F_GETFL, 0);
        return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
    }

    inline int bind(Handle socket, const sockaddr_in& address)
    {
#if defined(_WIN32)
        const int address_length = static_cast<int>(sizeof(address));
#else
        const socklen_t address_length = static_cast<socklen_t>(sizeof(address));
#endif
        return ::bind(socket, reinterpret_cast<const sockaddr*>(&address), address_length);
    }

    inline int listen(Handle socket)
    {
        return ::listen(socket, 1);
    }

    inline Handle accept(Handle socket, sockaddr_in& address)
    {
#if defined(_WIN32)
        int address_length = sizeof(address);
#else
        socklen_t address_length = sizeof(address);
#endif
        return ::accept(socket, reinterpret_cast<sockaddr*>(&address), &address_length);
    }

    inline void close(Handle socket)
    {
#if defined(_WIN32)
        closesocket(socket);
#else
        ::close(socket);
#endif
    }

    inline int lastError()
    {
#if defined(_WIN32)
        return WSAGetLastError();
#else
        return errno;
#endif
    }

    inline bool isAddressInUse(int error)
    {
#if defined(_WIN32)
        return error == WSAEADDRINUSE;
#else
        return error == EADDRINUSE;
#endif
    }

    inline int send(Handle socket, const char* data, int size)
    {
#if defined(_WIN32)
        return ::send(socket, data, size, 0);
#else
        return static_cast<int>(::send(socket, data, static_cast<std::size_t>(size), MSG_NOSIGNAL));
#endif
    }

    inline int receive(Handle socket, char* data, int size)
    {
        return static_cast<int>(::recv(socket, data, size, 0));
    }

    inline bool isReadable(Handle socket)
    {
        fd_set read_set{};
        FD_ZERO(&read_set);
        FD_SET(socket, &read_set);

        timeval timeout{};
#if defined(_WIN32)
        const int ready = ::select(0, &read_set, nullptr, nullptr, &timeout);
#else
        const int ready = ::select(socket + 1, &read_set, nullptr, nullptr, &timeout);
#endif
        return ready > 0 && FD_ISSET(socket, &read_set);
    }
}

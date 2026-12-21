# Daytime Server Proxy

A multithreaded TCP proxy in C. When a client connects, it asks a NIST server for the time and passes the answer back to the client. Built for CS 460 (Computer Networks) at NAU.

## Run

```bash
gcc server.c -o server -pthread
./server   # listens on port 6734
```

## Demo

[Watch the video demo](https://www.youtube.com/watch?v=wsr4uVEM3bg)

## Team

Aron Gebrezghr, Abel Gebrezghr

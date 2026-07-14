# aSockets

A C++17 library built from scratch to learn socket programming and WebSocket protocol implementations.

I'm doing this to learn how websockets work under the hood.

---

Currently, I have an HTTP request handler and a multi-threaded TCP socket server (implemented using Winsock2, which makes this library Windows-only) that forwards incoming requests to the handler.


<p align="center">
  <img src="assets/1.png" alt="HTTP Handler Data Flow" />
</p>
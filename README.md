# aSockets

A C++17 library built from scratch to learn socket programming and WebSocket protocol implementations.

I am doing this to learn how websockets work under the hood.

---

Currently, I have an HTTP request handler, a WebSocket handshake implementation (using OpenSSL), and a multi-threaded TCP socket server (implemented using Winsock2, which makes this library Windows-only) that forwards incoming requests to the handler.

## The Complete Socket Flow

Here is the complete diagram showing how the server accepts connections, delegates them to independent threads, and uses the handler to respond to clients. 

<p align="center">
  <img src="assets/5.png" alt="Complete Socket Flow Diagram" />
</p>

To see how this works step-by-step under the hood, we can break it down into three stages:

### Step 1: The Main Thread Idle Loop

The main thread starts up, binds to port 8080, and sits in a loop. It keeps checking if any clients are trying to connect. If there are no connections, it just continues waiting, effectively blocking and saying "no connections yet" until something happens.

<p align="center">
  <img src="assets/2.png" alt="Main Thread Idle Loop" />
</p>

### Step 2: Connection and Thread Hand-off

When a client initiates a connection, the main thread accepts it. Instead of processing the client itself, the main thread immediately tells a background thread to handle the client. The main thread then loops back to listen on port 8080 again, keeping the server responsive.

<p align="center">
  <img src="assets/3.png" alt="Thread Handoff" />
</p>

### Step 3: Handling the Request and Sending the Response

The client sends a POST request to the assigned worker thread. The thread receives the raw bytes, redirects them to the HTTP Handler, gets a 200 OK response with the payload, transmits it back to the client over the socket, and finally closes the connection.

<p align="center">
  <img src="assets/4.png" alt="Request Processing and Response" />
</p>

### Step 4: The WebSocket Handshake

When a client initiates a WebSocket connection, the request is forwarded to `HttpHandler` which detects the upgrade headers, computes the handshake signature using OpenSSL (SHA-1 & Base64), and returns a `101 Switching Protocols` response. The worker thread transmits this response to the client and currently terminates the socket connection immediately after completing this handshake.

<p align="center">
  <img src="assets/6.png" alt="WebSocket Handshake Flow" />
</p>

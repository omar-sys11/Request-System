# Campus Request System

A C++/Qt desktop application for exchanging live campus requests. Developed as a collaborative university project, it lets students create help requests and share their status with other connected users.

## Features

- Desktop interface for sign-up, login, a request feed and request creation.
- Live request creation, acceptance and closure events over TCP.
- Local SQLite user database and in-memory request management.
- Optional AI teaching assistant using the OpenAI API.
- GoogleTest/GoogleMock unit tests for application logic.

## Architecture

```mermaid
flowchart LR
    A[Qt desktop client] <-->|JSON over TCP| S[Boost.Asio relay server]
    B[Qt desktop client] <-->|JSON over TCP| S
    A --> D[(Local SQLite users)]
    B --> E[(Local SQLite users)]
    A --> O[Optional AI assistant]
```

`NetworkClient` manages event-driven Qt socket communication. The server accepts TCP connections and broadcasts request events to other connected clients. Each desktop client manages its request state with `RequestManager`. `DatabaseManager` stores local user records using Qt's SQLite driver.

## Build and run

Requirements: a C++17 compiler, CMake 3.16+, Boost headers, Qt 6 (Core, Widgets, Network, SQL), the Qt SQLite driver and GoogleTest/GoogleMock.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run the `server` executable, then start `feedSystem`. Open a second desktop client to try live request updates. Enter the server's host address and port `12345` on the login screen. For a local server, use `127.0.0.1`. On multi-configuration generators the executables are typically under `build/Release/`.

The optional AI teaching assistant reads `OPENAI_API_KEY` from the client process environment. Use your own key locally and keep it outside version control.

## Implementation status

Account data is local and request events are relayed in real time. Central account authentication and durable request history require additional server-side implementation. Run the prototype on a trusted network or over a secure tunnel.

The relay uses asynchronous Boost.Asio operations with one event loop. Each connection owns a bounded read buffer and an ordered outgoing queue. A newline marks the end of each JSON message, allowing the clients to recognize messages even when TCP splits or combines writes.

## Containerized server

Only the headless relay needs to run on the cloud server. The desktop Qt program runs on each user's computer.

```sh
docker build -t request-relay .
docker run --rm --name request-relay -p 127.0.0.1:12345:12345 request-relay
```

From another terminal, run `python3 tests/relay_smoke.py` to verify the relay with simulated clients. The container is built with a separate C++ compiler stage and runs as a non-root user.

For an EC2 demonstration, build and start this container on the instance, then connect through an SSH tunnel:

```sh
ssh -N -L 12345:127.0.0.1:12345 ubuntu@EC2_PUBLIC_IP
```

Use `127.0.0.1:12345` in the Qt client while the tunnel is open. Keep the instance's TCP port 12345 private and restrict its SSH access to your IP address. This avoids exposing the prototype's unauthenticated relay to the public internet.

### Cloud deployment procedure

1. Launch an eligible small Linux EC2 instance in your AWS account, with a security group that permits SSH from your own IP address. Keep port 12345 closed to external traffic.
2. Install Docker and Git on the instance. On Ubuntu, for example, use `sudo apt-get update && sudo apt-get install -y docker.io git`.
3. Clone this repository on the instance and check out the intended release branch.
4. Build the Docker image and run it with the loopback port binding above. Use `sudo docker` if your Linux user has no access to the Docker daemon.
5. Establish the SSH tunnel from your workstation and run the smoke test through the tunnel. Then start two compatible Qt clients and check the request lifecycle manually.
6. Stop or terminate the demo instance when finished, depending on the remaining work and billing plan.

The EC2 instance is the virtual machine on which Docker runs. The image bundles the compiled relay and its runtime environment, while the container is the running process. Docker's port mapping forwards connections to the relay inside that container. The SSH tunnel provides an encrypted path from the workstation to the instance's private listener.

For account and cost details, see [AWS Free Tier](https://aws.amazon.com/free/) and [EC2 SSH connection guidance](https://docs.aws.amazon.com/AWSEC2/latest/UserGuide/connect-to-linux-instance.html).

## Repository structure

```text
include/        Qt widgets, models, services and network interfaces
src/            Application implementation and TCP relay
tests/          Application logic tests
CMakeLists.txt  Build configuration
```

## Credits

Developed as a group university project. The repository's commit history preserves the contributions of the original team.

Omar (`omar-sys11`) contributed across the application, including request creation, the AI assistant, Qt network integration, build configuration and team integration. The repository also includes his subsequent containerization and network reliability work.

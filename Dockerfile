FROM debian:13-slim

RUN apt-get update && \
    apt-get install -y --no-install-recommends gcc libc6-dev make check pkg-config valgrind && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .
RUN make

CMD ["make", "test"]

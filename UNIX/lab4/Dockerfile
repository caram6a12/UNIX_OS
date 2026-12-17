FROM debian:bookworm-slim AS builder
RUN apt-get update \
    && apt-get install -y --no-install-recommends gcc libc6-dev librabbitmq-dev libmicrohttpd-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY src/ .
RUN gcc -Wall -O2 -o api api.c queue.c -lrabbitmq -lmicrohttpd \
    && gcc -Wall -O2 -o worker worker.c queue.c -lrabbitmq

FROM debian:bookworm-slim AS api
RUN apt-get update \
    && apt-get install -y --no-install-recommends librabbitmq4 libmicrohttpd12 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /src/api /usr/local/bin/api
USER nobody
CMD ["api"]

FROM debian:bookworm-slim AS worker
RUN apt-get update \
    && apt-get install -y --no-install-recommends librabbitmq4 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /src/worker /usr/local/bin/worker
USER nobody
CMD ["worker"]

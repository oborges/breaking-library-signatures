# Linux reproduction with the full DYNAMIC signature (ltrace -- the closest open
# tool to LIBSIG's library-call trace) and the freestanding v6 (empty signature).
#
# Build/run with Podman (reads this Dockerfile automatically):
#     podman build -t libsig-poc .
#     podman run --rm libsig-poc
# Docker works the same: docker build -t libsig-poc . ; docker run --rm libsig-poc
FROM ubuntu:24.04
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential ltrace binutils ca-certificates \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /poc
COPY . /poc
RUN chmod +x *.sh && make -s clean && make -s all

CMD ["bash", "run_container.sh", "16"]

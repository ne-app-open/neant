FROM debian

# Update & upgrade APT.

ENV DISTRO=NeANT
ENV VENDOR=Ne.app

RUN apt-get update && apt-get upgrade -y

# Blobs for the private NeANT parts.
RUN mkdir /blobs

COPY ./ ./src/

# Expose ports for file sharing/debugging.

# Reserved begin.

EXPOSE 8080/tcp
EXPOSE 8080/udp

# EOF

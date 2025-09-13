FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
    build-essential \
    git \
    cmake \
    wget \
    unzip \
    curl \
    ca-certificates && \
    update-ca-certificates && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY commons/ ./commons/
COPY utils/ ./utils/
COPY master/ ./master/
COPY query_control/ ./query_control/
COPY worker/ ./worker/
COPY storage/ ./storage/

RUN cd commons && make clean && make install
RUN cd utils && make clean && make
RUN cd commons && make clean && make
RUN cd commons && make clean && make
RUN cd commons && make clean && make

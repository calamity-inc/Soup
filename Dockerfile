FROM alpine:3.22.1

RUN apk add --no-cache php clang linux-headers

# Compile Soup
COPY . /app/Soup
WORKDIR /app/Soup
RUN php build_lib.php

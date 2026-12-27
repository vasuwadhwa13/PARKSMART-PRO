FROM gcc:14-bookworm

WORKDIR /app
COPY . .

RUN gcc -std=c11 -Wall -Wextra -O2 \
    backend/main.c backend/parking.c backend/server.c \
    -o /usr/local/bin/parksmart

# The application reads Render's PORT environment variable.
EXPOSE 10000

# Keep the working directory at backend/ because the existing C data layer
# stores its files at ../data/vehicles.txt and ../data/history.txt.
WORKDIR /app/backend
CMD ["/usr/local/bin/parksmart"]

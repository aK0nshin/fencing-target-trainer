FROM pio-esp32:latest

# Закрепляем платформу и инструменты конкретной платы в собственном образе.
COPY platformio.ini /tmp/pio-seed/platformio.ini
RUN pio pkg install --project-dir /tmp/pio-seed

WORKDIR /workspace
CMD ["/bin/bash"]

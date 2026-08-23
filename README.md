# Qr-code
va créer un QR code

## Gtkmm v4.0 nécessaire
https://gtkmm.gnome.org/en/

## Pour compiler
g++ -std=c++17 -Wall -Wextra -O2 -g main.cpp src/*.cpp -I include $(pkg-config --cflags --libs gtkmm-4.0) -o qr

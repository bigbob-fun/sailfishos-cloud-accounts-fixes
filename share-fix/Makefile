CXXFLAGS ?= -O2 -g
QT := $(shell pkg-config --cflags --libs Qt5Network Qt5Core nemotransferengine-qt5 nemotransferengine-qt5)
all: libonedrive-share-authfix.so nemo-transfer-engine-authfix
nemo-transfer-engine-authfix: src/launcher.c
	$(CC) $(CFLAGS) -O2 -std=c99 -o $@ src/launcher.c
libonedrive-share-authfix.so: src/authfix.cpp src/authfix.map
	$(CXX) $(CXXFLAGS) -fPIC -shared -std=c++11 -o $@ src/authfix.cpp $(QT) -ldl -Wl,--version-script=src/authfix.map
install:
	install -D -m 0755 libonedrive-share-authfix.so $(DESTDIR)/usr/lib64/onedrive-share-authfix/libonedrive-share-authfix.so
	install -D -m 0755 nemo-transfer-engine-authfix $(DESTDIR)/usr/libexec/onedrive-share-authfix/nemo-transfer-engine-authfix
	install -D -m 0644 src/50-onedrive-authfix.conf $(DESTDIR)/usr/lib/systemd/user/transferengine.service.d/50-onedrive-authfix.conf
clean:
	rm -f libonedrive-share-authfix.so nemo-transfer-engine-authfix

// Olaireky for Linux (ZacOS 9, and any Qt desktop): which app sent and
// received how much, and with whom. It runs only while looked at;
// whitegated (WhiteGate's service) keeps the record.
#include <QApplication>
#include <QIcon>

#include "window.h"

int main(int argc, char **argv) {
	QApplication app(argc, argv);
	QApplication::setOrganizationName("olaireky");
	QApplication::setApplicationName("olaireky");
	QApplication::setApplicationDisplayName("Olaireky");
	QApplication::setApplicationVersion(OLAIREKY_VERSION);
	QApplication::setDesktopFileName("olaireky");
	QApplication::setWindowIcon(QIcon::fromTheme("olaireky"));
	Window w;
	w.show();
	return app.exec();
}

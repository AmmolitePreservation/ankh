#include <QApplication>
#include <QCloseEvent>
#include <QWidget>

namespace {

class Target : public QWidget {
public:
  explicit Target(bool isRefusing) : isRefusing(isRefusing) {}

protected:
  void closeEvent(QCloseEvent* event) override
  {
    if (isRefusing) {
      event->ignore();
    } else {
      event->accept();
    }
  }

private:
  bool isRefusing;
};

}

int main(int argc, char* argv[])
{
  QApplication application(argc, argv);
  Target window(application.arguments().contains(QStringLiteral("--refuseClose")));
  window.setWindowTitle(QStringLiteral("sessionTarget"));
  window.resize(200, 100);
  window.show();
  return application.exec();
}

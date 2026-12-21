// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "paperrockscissors.h"
#include "paperrockscissorsmenudialog.h"
#include "paperrockscissorssimulation.h"
#include "qtpaperrockscissorsmaindialog.h"
#include "qtpaperrockscissorsmenudialog.h"
#include "qtpaperrockscissorswidget.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_does_beat()
{
  ribi::TestPaperRockScissors();
  using Prs = ribi::PaperRockScissors;
  check(ribi::DoesBeat(Prs::rock, Prs::scissors), "Rock beats scissors");
  check(!ribi::DoesBeat(Prs::scissors, Prs::rock), "Scissors do not beat rock");
}

void test_simulation()
{
  using Simulation = ribi::prs::PaperRockScissorsSimulation;
  for (const auto init: {Simulation::Initialization::random, Simulation::Initialization::vertical_bands})
  {
    Simulation s(20, 30, init, 42);
    check(s.GetInitialization() == init, "GetInitialization");
    check(s.GetGrid().size() == 30, "The grid has the height");
    check(s.GetGrid()[0].size() == 20, "The grid has the width");
    std::set<ribi::PaperRockScissors> types;
    for (const auto& row: s.GetGrid()) { types.insert(row.begin(), row.end()); }
    check(types.size() == 3, "All three types are present at the start");
    s.Next();
    check(s.GetGrid().size() == 30, "The grid keeps its size");
  }
  Simulation s(20, 30, Simulation::Initialization::random, 42);
  s.SetInitialization(Simulation::Initialization::vertical_bands);
  check(s.GetInitialization() == Simulation::Initialization::vertical_bands, "SetInitialization");
}

void test_menu_dialog()
{
  ribi::prs::MenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"PaperRockScissors", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"PaperRockScissors"} ) == 0, "Without arguments, show the help");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_widget()
{
  QtPaperRockScissorsWidget w(30, 20, QtPaperRockScissorsWidget::Init::vertical_bands, 42);
  w.show();
  w.repaint();
  w.SetAll(40, 30, QtPaperRockScissorsWidget::Init::random, 1);
  QApplication::processEvents();
  w.repaint();
  check(w.isVisible(), "The widget is shown");
}

void test_qt_main_dialog()
{
  QtPaperRockScissorsMainDialog d;
  d.show();
  d.findChild<QSpinBox*>("box_width")->setValue(50);
  d.findChild<QSpinBox*>("box_height")->setValue(40);
  d.findChild<QSpinBox*>("box_rng_seed")->setValue(3);
  QComboBox * const box = d.findChild<QComboBox*>("box_initialization_type");
  for (int i = 0; i != box->count(); ++i) { box->setCurrentIndex(i); }
  check(box->count() == 2, "Two initialization types");
}

void test_qt_menu_dialog()
{
  ribi::QtPaperRockScissorsMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_does_beat();
  test_simulation();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_widget();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}

#ifndef VNOTE_QTCOMPAT_H
#define VNOTE_QTCOMPAT_H

#include <QDropEvent>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QFuture>
#include <QMouseEvent>
#include <QObject>
#include <QPair>
#include <QWheelEvent>
#include <QtGlobal>

#include <memory>
#include <utility>

// Qt 5 provides no qHash(QPair) overload; compose the two members' hashes the
// way Qt 6's qHash(QPair) does. Declared in the global namespace beside QPair
// so QHash's argument-dependent lookup finds it for QPair keys.
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
template <typename T1, typename T2>
inline uint qHash(const QPair<T1, T2> &p_key, uint p_seed = 0) noexcept {
  return ::qHash(p_key.first, ::qHash(p_key.second, p_seed));
}
#endif

// The QFormLayout helper below needs QtWidgets headers. core_services includes
// this file without linking Qt::Widgets, so gate the include (and the helper)
// on the module define Qt sets for every target that links the module.
#ifdef QT_WIDGETS_LIB
#include <QFormLayout>
#include <QWidget>
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QByteArrayView>
#include <QEnterEvent>
#else
#include <QByteArray>
#include <QEvent>
#endif

namespace vnotex {

// Type alias for the buffer view type. On Qt6 this is a non-owning
// QByteArrayView; on Qt5 we fall back to QByteArray (cheap COW) since
// QByteArrayView does not exist. Both are convertible to QString::fromUtf8.
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
using QByteArrayViewCompat = QByteArrayView;
#else
using QByteArrayViewCompat = QByteArray;
#endif

// Type alias for the parameter type of QWidget::enterEvent.
// Qt6 introduced QEnterEvent; Qt5 still uses QEvent here.
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
using EnterEventCompat = QEnterEvent;
#else
using EnterEventCompat = QEvent;
#endif

// QFileInfo::isSymbolicLink()/isJunction() only exist on every supported kit
// from Qt 6 (they were added in 5.15.0, so pre-5.15 kits lack them). Qt 5's
// isSymLink() reports symbolic links and, on Windows, junctions, so it stands
// in for the pair; a separate junction probe does not exist there.
inline bool fileInfoIsSymbolicLink(const QFileInfo &p_info) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_info.isSymbolicLink();
#else
  return p_info.isSymLink();
#endif
}

inline bool fileInfoIsJunction(const QFileInfo &p_info) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_info.isJunction();
#else
  return false;
#endif
}

// QMouseEvent/QWheelEvent::position() (QPointF) and QMouseEvent::globalPosition()
// are Qt 6 only; Qt 5 has pos()/globalPos() (QPoint).
inline QPoint eventPosition(const QMouseEvent &p_event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_event.position().toPoint();
#else
  return p_event.pos();
#endif
}

inline QPoint eventPosition(const QWheelEvent &p_event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_event.position().toPoint();
#else
  return p_event.pos();
#endif
}

inline QPoint eventPosition(const QDropEvent &p_event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_event.position().toPoint();
#else
  return p_event.pos();
#endif
}

inline QPoint eventGlobalPosition(const QMouseEvent &p_event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_event.globalPosition().toPoint();
#else
  return p_event.globalPos();
#endif
}

// QJsonValue::fromJson(QByteArrayView) is Qt 6 only. Qt 5 parses via
// QJsonDocument::fromJson on a QByteArray and takes the document's value.
inline QJsonValue jsonValueFromUtf8(const char *p_data, qsizetype p_size) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return QJsonValue::fromJson(QByteArrayView(p_data, p_size));
#else
  return QJsonDocument::fromJson(QByteArray::fromRawData(p_data, static_cast<int>(p_size))).object();
#endif
}

// QFormLayout::setRowVisible is Qt 6.4+; Qt 5 hides the row's label and field.
#ifdef QT_WIDGETS_LIB
inline void formLayoutSetRowVisible(QFormLayout *p_layout, QWidget *p_field, bool p_visible) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
  p_layout->setRowVisible(p_field, p_visible);
#else
  if (auto *label = p_layout->labelForField(p_field)) {
    label->setVisible(p_visible);
  }
  p_field->setVisible(p_visible);
#endif
}
#endif // QT_WIDGETS_LIB

// QFuture::takeResult() is Qt 6 only. Qt 5 falls back to a copy; callers that
// delete the watcher right after still release the stored result immediately.
template <typename T> T futureTakeResult(QFuture<T> p_future) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return p_future.takeResult();
#else
  return p_future.result();
#endif
}

// int/long tag dispatch: the int overload wins (exact int() conversion) when
// the functor accepts the delivered arguments; the SFINAE-substituted long
// overload calls the functor with none when it does not.
template <typename F, typename... A>
auto invokeWithArgsImpl(F &p_f, int, A &&... p_args)
    -> decltype(void(p_f(std::forward<A>(p_args)...))) {
  p_f(std::forward<A>(p_args)...);
}
template <typename F, typename... A>
void invokeWithArgsImpl(F &p_f, long, A &&... /*delivered args the functor ignores*/) {
  p_f();
}
template <typename F, typename... A>
void invokeWithArgs(F &p_f, A &&... p_args) {
  invokeWithArgsImpl(p_f, int(), std::forward<A>(p_args)...);
}

// Qt::SingleShotConnection is Qt 6 only. The Qt 5 branch self-disconnects on
// first delivery; the shared holder is released when the connection (and with
// it the lambda) is destroyed, whether or not the signal ever fired.
template <typename Sender, typename Signal, typename Context, typename Functor>
QMetaObject::Connection connectSingleShot(Sender &&p_sender, Signal &&p_signal, Context &&p_context,
                                          Functor &&p_functor,
                                          Qt::ConnectionType p_type = Qt::AutoConnection) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return QObject::connect(std::forward<Sender>(p_sender), std::forward<Signal>(p_signal),
                          std::forward<Context>(p_context), std::forward<Functor>(p_functor),
                          static_cast<Qt::ConnectionType>(p_type | Qt::SingleShotConnection));
#else
  auto connection = std::make_shared<QMetaObject::Connection>();
  *connection = QObject::connect(
      std::forward<Sender>(p_sender), std::forward<Signal>(p_signal),
      std::forward<Context>(p_context),
      // A generic lambda forwards the signal's arguments to the functor so
      // single-shot works for parameterised signals (e.g. finished(Result));
      // the invokeWithArgs pair discards the delivered arguments when the
      // functor takes none (the C-ellipsis overload ranks below the
      // SFINAE-constrained one).
      [functor = std::forward<Functor>(p_functor), connection](auto &&... p_args) mutable {
        QObject::disconnect(*connection);
        invokeWithArgs(functor, std::forward<decltype(p_args)>(p_args)...);
      },
      p_type);
  return *connection;
#endif
}

} // namespace vnotex

#endif // VNOTE_QTCOMPAT_H

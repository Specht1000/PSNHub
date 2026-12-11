# C++ and Qt walkthrough

## 1. Start with main.cpp

A `QGuiApplication` owns the event loop. `QQmlApplicationEngine` loads the visual tree. The application creates a `DashboardController` before the engine so that the controller outlives the QML objects that bind to it.

The GUI executable is compiled C++. Python is used only for the PSN adapter, not for rendering or native application state.

## 2. Understand QObject properties

In `DashboardController.h`, this declaration exposes a native value to QML:

```cpp
Q_PROPERTY(QVariantMap profile READ profile NOTIFY profileChanged)
```

`READ profile` calls the C++ getter. `NOTIFY profileChanged` tells QML when to reevaluate bindings. The controller emits the signal only after an entire response is validated.

In QML:

```qml
property var profile: dashboard.profile
Text { text: profile.onlineId }
```

A value update in C++ therefore changes the rendered text without manually redrawing the screen.

## 3. Follow a user action

The Connect button calls `connectPsn(token)`, declared with `Q_INVOKABLE`. The method checks the input, clears stale data, marks the app busy, and starts a QProcess. The token goes through a stdin pipe rather than the process arguments.

The UI clears its password field after submission. The application does not save credentials. Memory clearing is best effort; QString and Python strings may have transient copies. The helper retains its PSNAWP session in memory until disconnect or application exit, processing refresh commands over stdin.

## 4. Learn signals and asynchronous work

`QProcess::started` sends the credential. `readyReadStandardOutput` collects newline-delimited messages without blocking, handling partial and multiple frames. `snapshot` updates the profile, `progress` extends the inactivity deadline, `ready` schedules the next refresh after 60 seconds, and `trophy` queues a notification. `finished` detects a terminated session. Qt continues handling touch and animation events while PSNAWP waits for HTTPS responses.

## 5. Separate parsing from I/O

`Profile::parse` is a small C++ function independent of networking and QML. It rejects missing counters, fractional or negative levels, and game completion outside 0–100. It builds a candidate result and assigns it only after validation.

Read `tests/cpp/profile_tests.cpp` and `controller_tests.cpp` to see malformed responses, credential failure, disconnect cleanup and cooldown behavior exercised without any PSN requests.

## Suggested next exercise

Add an aggregate trophy total as a read-only Q_PROPERTY, derive it from the four validated counters, and bind it to a new QML label. Preserve the disconnected placeholder and explicit demo state. This is intentionally not implemented yet, so the owner can make a first small C++/QML change.

## References

- https://doc.qt.io/qt-6/cmake-get-started.html
- https://doc.qt.io/qt-6/qtqml-cppintegration-exposecppattributes.html
- https://doc.qt.io/qt-6/qprocess.html
- https://psnawp.readthedocs.io/

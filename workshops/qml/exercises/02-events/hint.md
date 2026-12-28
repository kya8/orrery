## 02 · Hints

1. The default is `Qt::AutoConnection`. With the beacon running on the
   application thread you will see the values arrive before the marker.
2. Use the five-argument overload with `&beacon`, `&Beacon::pulse`,
   `&app` and `receive`, in that order. The last argument is a
   `Qt::ConnectionType`.
3. Look at how the verdict asks `invokeMethod` to defer its work. The
   same enum value works for `connect`.

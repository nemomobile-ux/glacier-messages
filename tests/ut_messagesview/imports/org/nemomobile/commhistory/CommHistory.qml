import QtQuick

// The constants of the real type that MessagesView uses
QtObject {
    enum Direction { UnknownDirection, Inbound, Outbound }
    enum Status { UnknownStatus, SendingStatus, TemporarilyFailedStatus, SentStatus, DeliveredStatus, FailedStatus }
}

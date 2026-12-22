#ifndef CONSTANTS_H
#define CONSTANTS_H

// The account of the phone messages: libcommhistory compares phone numbers only for ring/tel accounts, so
// +420777123456 and 777123456 are one conversation. glacier-messages uses the same account.
#define LOCAL_UID QString("/org/freedesktop/Telepathy/Account/ring/tel/account0")

#define MESSAGING_SERVICE_NAME QString("org.nemomobile.qmlmessages")
#define MESSAGING_INTERFACE QString("org.nemomobile.qmlmessages")
#define START_CONVERSATION_METHOD QString("startConversation")

#endif // CONSTANTS_H

#ifndef CONSTANTS_H
#define CONSTANTS_H

// The accounts of the phone messages, one per modem, named as telepathy-ring names its accounts: the prefix and the
// name of the oFono modem, for example .../ring/tel/ril_0. libcommhistory compares phone numbers only for ring/tel
// accounts, so +420777123456 and 777123456 are one conversation.
#define RING_ACCOUNT_PREFIX QString("/org/freedesktop/Telepathy/Account/ring/tel/")
// The account without a modem, and of the conversations from before the accounts per modem
#define DEFAULT_ACCOUNT QString("/org/freedesktop/Telepathy/Account/ring/tel/account0")

#define MESSAGING_SERVICE_NAME QString("org.nemomobile.qmlmessages")
#define MESSAGING_INTERFACE QString("org.nemomobile.qmlmessages")
#define START_CONVERSATION_METHOD QString("startConversation")

#endif // CONSTANTS_H

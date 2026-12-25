#!/bin/bash
# Makes a new home folder for the UI test: five contacts of contacts.vcf, one with three numbers and one with a photo,
# and six conversations, two of them with a number that is not in the address book. The ctest environment points HOME
# and the XDG folders into the new folder.
# Usage: prepare-home.sh HOME
set -e
ring=/org/freedesktop/Telepathy/Account/ring/tel/account0

# message GROUP|new NUMBER in|out MINUTES_AGO TEXT: "new" starts a conversation and prints its id
function message {
    local when
    local group=(-group "$1")
    if [ "$1" = new ]; then
        group=(-newgroup)
    fi
    when=$(date -d "-$4 minutes" +%Y%m%d:%H:%M)
    commhistory-tool add "${group[@]}" -sms "-$3" -startTime "$when" -endTime "$when" -text "$5" $ring "$2" \
        | sed -n 's/^Added group //p'
}

rm -rf "$1"
mkdir -p "$1"
vcardconverter "$(dirname "$0")/contacts.vcf"

aisha=$(message new +2547129913596 in 2900 "Hi! Are you coming to the workshop on Saturday?")
message "$aisha" +2547129913596 out 2880 "Yes, I'll be there at ten."
message "$aisha" +2547129913596 in 2875 "Great, bring your PinePhone."
oliver=$(message new +4477009304498 in 1500 "The package is at the reception.")
message "$oliver" +4477009304498 out 1490 "Thank you, I'll pick it up this afternoon."
nora=$(message new +38591203849 out 300 "Příliš žluťoučký kůň úpěl ďábelské ódy.")
message "$nora" +38591203849 in 290 "That is a long message to test how the bubble wraps its text. It has several sentences, \
some of them short. Others go on for a while, so that the text needs at least four lines on a narrow screen."
message new +353877179542 in 15 "Call me when you have a minute." > /dev/null
message new +420987654321 in 5 "Unknown number: this conversation has no contact." > /dev/null
# The oldest conversation: 30 messages, one every ten minutes, more than one screen and more than the first chunk of
# 25 that the conversation model loads
long=new
for i in $(seq -w 1 30); do
    direction=in
    if [ $((10#$i % 3)) = 0 ]; then
        direction=out
    fi
    group=$(message "$long" +447700900123 $direction $((6000 - 10#$i * 10)) "Message $i")
    if [ "$long" = new ]; then
        long=$group
    fi
done

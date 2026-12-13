#include "end/ENDModel.h"

ENDModel::ENDModel()
    : jam::Model (jam::Identifier::toType (Id::end))
{
    static constexpr int maximumMessageLength { 4096 };

    addText (jam::Identifier::toType (Id::overlay), Id::message, {}, maximumMessageLength);
}

void ENDModel::setMessage (std::string_view text)
{
    storeValue (jam::Identifier::toType (Id::overlay), Id::message, text.data(), static_cast<int> (text.size()));
}

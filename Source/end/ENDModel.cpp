#include "end/ENDModel.h"

ENDModel::ENDModel()
    : jam::Model (jam::Identifier::toType (Id::end))
{
    static constexpr int maximumMessageLength { 4096 };

    auto overlayRow { getOrCreateChildWithName (jam::Identifier::toType (Id::overlay)) };
    createAndAddParameter<jam::ParameterText> (overlayRow, Id::message, jam::String {}, maximumMessageLength);
}

void ENDModel::setMessage (std::string_view text)
{
    auto* param { getParameter<jam::ParameterText> (jam::Identifier::toType (Id::overlay), Id::message) };
    assert (param != nullptr and "ENDModel::setMessage: the overlay holds the message parameter");

    if (param != nullptr)
        param->setValue (text);
}

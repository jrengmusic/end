/**
 * @file ENDModel.h
 * @brief Root state model of the application — the single END-rooted tree.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
 * @class ENDModel
 * @brief Root jam::Model of the application — owns the END-rooted
 *        tree that every session, tab, and pane row is appended under.
 *
 * The constructor adds the Id::message text parameter of the OVERLAY row. The owner
 * establishes this invariant one time, so each consumer (ConfigModel, MessageOverlay)
 * can trust that the parameter exists.
 */
class ENDModel
    : public jam::Model
    , public jam::Instance<ENDModel>
{
public:
    /** @brief Creates the END root tree and the Id::message text parameter of the OVERLAY row. */
    ENDModel();
    /** @brief Defaulted destructor for ENDModel class. */
    ~ENDModel() override = default;

    /** @brief Stores a message in the Id::message text parameter of the OVERLAY row.
     *  Any thread can call it, because jam::Model::storeValue() is lock-free.
     *  @param text  Message text to display.
     */
    void setMessage (std::string_view text);

private:
    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (ENDModel)
};

#ifndef UI_IMAGE_STATE_IMAGE_MAP_H_
#define UI_IMAGE_STATE_IMAGE_MAP_H_

#include "dui/Image/StateImage.h"

namespace ui 
{
/** Mapping between control image types and state images
*/
class DUI_API StateImageMap
{
public:
    StateImageMap();

    /** Set the associated control interface
    */
    void SetControl(Control* pControl);

    /** Set image attributes
    * @param [in] stateImageType Image type, such as foreground/background image in the normal state, foreground/background image in the selected state, etc.
    * @param [in] stateType Image state, such as normal, focused, pressed, disabled, etc.
    * @param [in] strImagePath Image attribute string
    * @param [in] dpi DPI scaling manager interface
    */
    void SetImageString(StateImageType stateImageType, 
                        ControlStateType stateType, 
                        const std::string& strImagePath,
                        const DpiManager& dpi);

    /** Get image attributes
    *@param [in] stateImageType Image type, such as foreground/background image in the normal state, foreground/background image in the selected state, etc.
    *@param [in] stateType Image state, such as normal, focused, pressed, disabled, etc.
    */
    std::string GetImageString(StateImageType stateImageType, ControlStateType stateType) const;

    /** Whether there is an image for the Hovered state
    */
    bool HasHotImage() const { return HasHoveredImage(); }
    bool HasHoveredImage() const;

    /** Whether there are state images
    */
    bool HasStateImages(void) const;

    /** Whether there is an image of the specified type
    */
    bool HasStateImage(StateImageType stateImageType) const;

    /** Draw the image of the specified type and state
    * @param [in] pRender Render interface
    * @param [in] stateImageType Image type
    * @param [in] stateType Control state, used to select which image to draw
    * @param [in] sImageModify Additional attributes of the image
    * @param [out] pDestRect Returns the final destination rectangle for drawing the image
    * @return Returns true if drawing succeeded, otherwise false
    */
    bool PaintStateImage(IRender* pRender, 
                         StateImageType stateImageType, 
                         ControlStateType stateType, 
                         const std::string& sImageModify = "",
                         UiRect* pDestRect = nullptr);
    
    /** Get the image interface used to estimate the size (width and height) of the Control
    */
    Image* GetEstimateImage(StateImageType stateImageType) const;

    /** Get the image interface for the specified image type and state
    */
    Image* GetStateImage(StateImageType stateImageType, ControlStateType stateType) const;

    /** Get interfaces for all images
    */
    void GetAllImages(std::vector<Image*>& allImages) const;

    /** Clear the cache for all image types and release resources
    */
    void ClearImageCache();

    /** Stop animations of all images
    */
    void StopImageAnimation();

    /** Pause animation playback
     */
    void PauseImageAnimation();

    /** Get the image interface with the specified name
    */
    Image* FindImageByName(const std::string& imageName) const;

private:
    //Associated control interface
    Control* m_pControl;

    //State images for each image type (foreground/background images in the normal state; foreground/background images in the selected state)
    std::map<StateImageType, StateImage> m_stateImageMap;
};

} // namespace ui

#endif // UI_IMAGE_STATE_IMAGE_MAP_H_

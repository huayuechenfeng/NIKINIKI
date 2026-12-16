#include "platform/gles2_compat.h"

#include "nanovg.h"

#define NANOVG_GLES2_IMPLEMENTATION
#include "nanovg_gl.h"

// Replacing a large image in place can retain the original allocation on
// VideoCore. Drop the old object but keep the browsing UI's NanoVG ID.
bool replaceBrowsingTexture(NVGcontext *context, int image)
{
    GLNVGcontext *gl = static_cast<GLNVGcontext *>(nvgInternalParams(context)->userPtr);
    // Creating a new image can reallocate the texture table. Look up both
    // records only after the allocation has finished.
    const int small = nvgCreateImageRGBA(context, 1, 1, 0, 0);
    if (small <= 0)
        return false;
    GLNVGtexture *largeTexture = glnvg__findTexture(gl, image);
    GLNVGtexture *smallTexture = glnvg__findTexture(gl, small);
    const bool valid = largeTexture && smallTexture && smallTexture->tex &&
        largeTexture->flags == 0 && largeTexture->type == NVG_TEXTURE_RGBA &&
        glGetError() == GL_NO_ERROR;
    if (valid) {
        const GLuint oldName = largeTexture->tex;
        largeTexture->tex = smallTexture->tex;
        smallTexture->tex = oldName;
    }
    nvgDeleteImage(context, small);
    return valid;
}

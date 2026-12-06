// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT

#include "OgreBitesConfigDialog.h"
#include "OgreConfigDialogImp.h"

#ifdef OGRE_BITES_GLX_DIALOG_MODULE
#include "OgreLogManager.h"
#include <dlfcn.h>
#endif

namespace OgreBites {
#ifdef OGRE_BITES_GLX_DIALOG_MODULE
    // Argon: the GLX dialog is a separate module next to OgreBites, loaded the first time it is needed,
    // so libXaw and libXt are only required to show it. Without them there is no native dialog.
    static Ogre::ConfigDialog* loadGLXConfigDialog()
    {
        Dl_info bitesInfo;
        if (!dladdr((void*)&loadGLXConfigDialog, &bitesInfo) || !bitesInfo.dli_fname)
            return NULL;

        Ogre::String modulePath = bitesInfo.dli_fname;
        size_t lastSlash = modulePath.find_last_of('/');
        modulePath = (lastSlash == Ogre::String::npos ? Ogre::String() : modulePath.substr(0, lastSlash + 1)) +
                     OGRE_BITES_GLX_DIALOG_MODULE;

        void* module = dlopen(modulePath.c_str(), RTLD_NOW | RTLD_LOCAL);
        typedef Ogre::ConfigDialog* (*CreateDialogFunction)();
        CreateDialogFunction createDialog =
            module ? (CreateDialogFunction)dlsym(module, "createOgreBitesGLXConfigDialog") : NULL;
        if (!createDialog)
        {
            if (Ogre::LogManager* logManager = Ogre::LogManager::getSingletonPtr())
                logManager->logWarning("No native ConfigDialog: " + Ogre::String(dlerror()));
            return NULL;
        }

        return createDialog();
    }
#endif

    Ogre::ConfigDialog* getNativeConfigDialog() {
#if defined(OGRE_BITES_GLX_DIALOG_MODULE)
        static Ogre::ConfigDialog* dialog = loadGLXConfigDialog();
        return dialog;
#elif !defined(DISABLE_NATIVE_DIALOG)
        static ConfigDialog dialog;
        return &dialog;
#else
        return NULL;
#endif
    }
} /* namespace OgreBites */

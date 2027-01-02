#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "zombie_hud.h"

#include <stdio.h>

namespace
{
class CHudZombieExperience : public CHudBase
{
public:
    static CHudZombieExperience *s_Instance;

    int Init() override
    {
        s_Instance = this;
        gHUD.AddHudElem(this);
        gEngfuncs.pfnHookUserMsg("Exp", MsgFunc_Exp);
        Reset();
        return 1;
    }

    int VidInit() override
    {
        m_hExpSprite = SPR_Load("sprites/exp_sign.spr");
        return 1;
    }

    void Reset() override
    {
        m_iExperience = 0;
        m_flExpireTime = 0.0f;
        m_iFlags &= ~HUD_ACTIVE;
    }

    int Draw(float flTime) override
    {
        if (!(m_iFlags & HUD_ACTIVE))
            return 0;

        if (flTime >= m_flExpireTime)
        {
            m_iFlags &= ~HUD_ACTIVE;
            return 0;
        }

        const float remaining = m_flExpireTime - flTime;
        const float fade = remaining < 0.35f
            ? remaining / 0.35f : 1.0f;

        char text[32];
        sprintf(text, "EXP +%d", m_iExperience);

        const int spriteWidth = m_hExpSprite
            ? SPR_Width(m_hExpSprite, 0) : 0;
        int textWidth = 0;
        int textHeight = 0;
        GetConsoleStringSize(text, &textWidth, &textHeight);
        const int x = ScreenWidth - spriteWidth - textWidth - 18;
        const int y = YRES(42);

        if (m_hExpSprite)
        {
            SPR_Set(m_hExpSprite,
                    static_cast<int>(255.0f * fade),
                    static_cast<int>(210.0f * fade),
                    static_cast<int>(96.0f * fade));
            SPR_DrawAdditive(0, x, y, NULL);
        }

        DrawSetTextColor(255.0f * fade, 210.0f * fade,
                         96.0f * fade);
        DrawConsoleString(x + spriteWidth + 4, y + 2, text);
        return 1;
    }

private:
    static int MsgFunc_Exp(const char *name, int size, void *buffer)
    {
        BEGIN_READ(buffer, size);
        const int value = READ_BYTE();
        if (value < 0 || !s_Instance)
            return 1;

        s_Instance->m_iExperience = value;
        s_Instance->m_flExpireTime = gHUD.m_flTime + 2.0f;
        s_Instance->m_iFlags |= HUD_ACTIVE;
        return 1;
    }

    HSPRITE m_hExpSprite = 0;
    int m_iExperience = 0;
    float m_flExpireTime = 0.0f;
};

CHudZombieExperience *CHudZombieExperience::s_Instance = NULL;
CHudZombieExperience g_Experience;
}

void ZombieHudInit()
{
    g_Experience.Init();
}

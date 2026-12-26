# Pracovní prostředí Particle

Particle workspace je samostatný editor opakovaně použitelných 3D efektů. Efekt upravuje mimo aktivní Level a do herní scény se přidává příkazem **Add to Level**, nebo se spouští z kódu přes `ParticleEffect3D`.

![Konceptuální podoba Particle workspace](images/particle_workspace_concept.png)

Render je vizuální reference pro rozložení UI. Levá část představuje knihovnu efektů a strom uzlů efektu, střed celý simulovaný efekt a pravý panel vlastnosti právě vybraného emitoru. Spodní graf je nativní Godot `VisualShader` v režimu Particle; není to graf vztahů mezi emitory. Vybraný GPU emitor lze upravovat přímo ve vloženém shaderovém editoru.

Při návrhu práce s efekty zohledňujeme také [tutoriál ohně a jisker od Le Lu](https://www.youtube.com/watch?v=Y1ZBzIiP-v4) a [EffectTextureMaker od Mebiusbox](https://mebiusbox.github.io/contents/EffectTextureMaker/). Oheň, kouř a jiskry se skládají z více emitterů; sprite a další VFX textury jsou samostatné obrazové zdroje. Z Particle workspace je nyní dostupný první nativní generátor: vytváří průhledné textury, ukládá je jako PNG a umí je přiřadit vybranému emitoru. Efektová scéna pak uchovává běžný odkaz na PNG asset.

## Rozložení

Vzhled používá barvy aktuálního motivu Godotu: pozadí workspace má barvu pozadí editoru a každý panel (horní lišta, Emitters, náhled, Timeline & Logic, Properties) je samostatná plocha v barvě panelů s mezerou mezi nimi. Vybraná položka seznamu má akcentní proužek jako v Model workspace.

Rozložení vychází z UE5 Niagara a z particle editoru Source enginu (HL2):

- **Horní lišta dokumentu:** název efektu (dvojklik přejmenuje), stav uložení, **New**, **Open...**, **Save** a **Add to Level**.
- **Vlevo:** seznam stop (emitory i události) s tlačítky **Add**, **Duplicate** a **Remove**. Každá stopa má barevný proužek ve stejné barvě jako v časové ose a vpravo typ s ikonou (např. `GPU · 14` = GPU emitor se 14 částicemi, `Light`, `Shake`, `Sound`, `Decal`).
- **Menu Library** v horní liště vytvoří efekt z **FPS presetu** nebo znovu otevře nedávný efekt. Vyhledávací panel **Effect Library** pod seznamem stop je ve výchozím stavu skrytý, aby zbylo místo; zapne se v Library → Show Library Panel nebo v Layout. Náhledové obrázky presetů se vykreslí na pozadí hned po otevření pracovní obrazovky Particle a uloží se do `.godot/editor/fps_particle_thumbnails/` (podle buildu editoru), takže při dalším spuštění jsou v menu hned. Každý vestavěný efekt má zvolený čas snímku a úhel kamery. Krátké jevy jako záblesk hlavně nebo let nábojnice se v náhledu pod kurzorem přehrají zpomaleně. Rychlost efektu ve scéně zůstává stejná. Když myš chvíli (výchozí 1 s) zůstane na položce v menu Library nebo v panelu Effect Library, vedle ní se otevře větší náhled (280 px) s názvem a popisem, který efekt přehrává dokola (tooltip s popisem se pak nezobrazuje); zavře se, jakmile myš položku opustí. Zpoždění se mění v Editor Settings → FPS Studio → Particles → Library Hover Preview Delay (0 = vypnuto).

**Content Browser:** náhledy a živé tooltipy pro všechno, co jde ukázat ve 3D:

| Soubor | Náhled | Tooltip (najetí myší) |
|---|---|---|
| Scéna s kořenem ParticleEffect3D | snímek v první třetině života částic | efekt hraje ve smyčce |
| 3D scéna (rekvizity, postavy, prostředí) a importovaný model (`.glb`, `.gltf`, `.fbx`, `.blend`, `.dae`) | pohled 3/4 zarámovaný podle meshů | model se pomalu otáčí |
| Starý efekt (3D scéna s GPU/CPUParticles a skriptem) | částice v polovině života | emitory se spustí a přehrávají ve smyčce (bez skriptu, takže co efekt skládá skriptem, chybí) |
| Scéna s Decal bez meshů | decal na šedé ploše | stejně, otáčí se |
| Level (cesta obsahuje `/levels/` nebo název `level`) | šikmý pohled shora na celý level | stejný pohled, bez pohybu |
| Materiál 3D (Standard/ORM/ShaderMaterial se spatial shaderem) | koule od Godotu | koule s materiálem se otáčí |
| Shader `shader_type spatial` | koule se shaderem | koule se otáčí |
| Mesh (`.obj`, uložený `.tres`/`.res` mesh) | náhled od Godotu | mesh se otáčí |

Náhled se vytvoří na pozadí po startu editoru a po každé změně souboru, jeho `.import` nebo čehokoli, co ukazuje (textury, materiály, meshe, vnořené scény a shadery do hloubky 3 úrovní; skripty ne). Přemalovaná textura tak obnoví náhled všech modelů a scén, které ji používají. Evidence je v `.godot/editor/fps_asset_thumbnails.cfg`, takže snímek, který Godot uloží při uložení scény z 3D pohledu, se hned nahradí zarámovaným náhledem. Scény se pro náhled načtou bez skriptů, kamer, vlastního prostředí, zvuků a UI. 2D scény, skripty, data a nastavení náhled nedostávají.
- **Uprostřed:** 3D náhled s menu **View** a transportem (Play/Pause, Restart, čas, statistiky, Speed, Loop). Pod ním jsou záložky **Timeline** a **Particle Logic**.
- **Vpravo:** vybraný emitor jako **zásobník modulů**. Přepínač **All Properties** zobrazí kompletní nativní inspektory (Emitter, Process, Renderer).

Panely jde zavřít a znovu otevřít. Každý panel má v záhlaví křížek a menu **Layout** v horní liště obsahuje:

- přepínače **Emitters**, **Effect Library**, **Preview**, **Timeline & Logic** a **Properties**,
- **Open Timeline** / **Open Particle Logic** (otevře spodní panel na dané záložce, i když byl zavřený),
- **Maximize (Hide Preview)** (spodní panel zabere celý střed; totéž dělá tlačítko vpravo nahoře ve spodním panelu),
- **Separate Window** (přesune Timeline & Logic do samostatného okna; zavřením okna nebo křížkem v něm se panel vrátí na původní místo),
- **Reset Layout** (vše zobrazí a vrátí výchozí rozměry).

Všechny položky menu Layout mají editorové zkratky. Fungují, jen když je zobrazené Particle, a dají se přenastavit v **Editor → Editor Settings → Shortcuts** (skupina **Particle Workspace**, hledej „particle“). Výchozí zkratky jsou Option/Alt + číslo. Používají fyzické klávesy číselné řady, takže fungují stejně i na české klávesnici:

| Zkratka | Akce |
| --- | --- |
| Alt+1 | Emitters |
| Alt+2 | Effect Library |
| Alt+3 | 3D náhled (Preview) |
| Alt+4 | Timeline & Logic |
| Alt+5 | Properties |
| Alt+6 | Otevřít Timeline |
| Alt+7 | Otevřít Particle Logic |
| Alt+8 | Maximalizovat Timeline & Logic |
| Alt+9 | Timeline & Logic v samostatném okně |
| Alt+0 | Reset Layout |

Ve středu je vždy aspoň náhled nebo spodní panel. Náhled má minimální výšku a graf ho už nevytlačí; při přepnutí na Particle Logic s grafem dostane spodní panel aspoň polovinu výšky. Viditelnost bočních panelů (Emitters, Properties) se ukládá do rozložení editoru. Náhled a Timeline jsou po spuštění editoru vždy zobrazené. V užším okně (pod 1200 px) se lišty zhustí: Layout, Duplicate, Remove, Reset View, Pause a Restart jsou jen ikony, statistiky a popisek Speed se skryjí a postranní panely se zúží, aby se celé prostředí vešlo.

## Vytvoření a ukládání efektu

- **New** nabízí prázdný GPU/CPU efekt, šablony Burst, Fountain, Smoke a skupinu **FPS Presets**. Kořenem nového efektu je `ParticleEffect3D`.
- **Open** načte efektovou scénu `.tscn`. Starší efekt s kořenem `Node3D` se při otevření převede na `ParticleEffect3D` (potomci, transformace a metadata zůstanou); změna se zapíše při dalším uložení. Scéna, jejímž kořenem je přímo `GPUParticles3D` nebo `CPUParticles3D`, se zachová.
- **Save** ukládá celý dokument včetně emitorů, načasování a navázaných zdrojů jako `.tscn`. Textury jsou samostatné PNG soubory, na které odkazuje materiál emitoru.
- **Add to Level** přidá instanci efektu do právě upravované Level scény přes Undo/Redo.

## Zásobník modulů

Každý emitor se upravuje jako svislý zásobník karet. Karty obsahují vybrané nativní vlastnosti `GPUParticles3D` a `ParticleProcessMaterial` (nebo `CPUParticles3D`) s Godotovými editory vlastností, včetně min/max posuvníků pro rozsahy. Každá změna jde přes Undo/Redo a hned se projeví v náhledu.

| Modul | Obsah |
| --- | --- |
| Emitter | Emitting, Max Particles, **Amount Ratio**, Lifetime, náhodnost životnosti, One Shot, Burst (explosiveness), Randomness, Prewarm, Speed Scale, Local Space, **Stay in World when Attached**, Fixed FPS |
| Spawn Shape | tvar emise; zobrazuje jen parametry zvoleného tvaru (poloměr, rozměr boxu, prstenec včetně úhlu kužele, u Points a Directed Points textury bodů), offset a měřítko |
| Initial Velocity | směr, rozptyl, plochost, rychlost min/max, dědění rychlosti, **Orbit Speed** (kroužení kolem emitoru, s křivkou a středem) a **Align to Flight Direction** (osa Y částice míří ve směru letu: jiskry, déšť) |
| Forces | gravitace, lineární, radiální a tangenciální zrychlení, odpor, **Drag as Friction** |
| Color over Life | základní barva, gradient přes život, náhodná barva, záře přes život, variace odstínu a karta Alpha over Life s presety |
| Size over Life | velikost min/max a karta Scale over Life s presety |
| Render | náhled textury, **Generate Texture...**, textura, tint, blend (Mix/Add…), shading, natočení (billboard), barva částic, soft particles, velikost quadu, řazení, zarovnání |

Karta Emitter obsahuje i **Start Delay** a **Emission Length** (stejné hodnoty jako tažení v časové ose). Moduly mají řádky „… over Life“ s křivkami (`CurveTexture`) pro radiální rychlost, limit rychlosti, zrychlení, odpor, odstín, velikost podle rychlosti, úhel, rotaci a rychlost sprite sheetu. Render nabízí **Mesh** pro mesh částice (např. úlomky).

Menu **⋮** v záhlaví každé karty nabízí presety modulu (např. Fountain, Explosion (Radial), Gentle Rise, Forward Cone; Earth Gravity, Buoyant Smoke, Zero Gravity; barvy Fire, Smoke, Sparks, Magic; velikost Grow, Shrink, Pop In and Out; Additive Glow, Soft Alpha, Lit by Scene), **Copy Module**, **Paste Module** (do stejného modulu jiného emitoru) a **Reset to Defaults**. Vše jde vrátit přes Undo.

Volitelné moduly přidá **+ Module** a odebere křížek v záhlaví karty: **Rotation** (úhel a rotace spritu, pro mesh částice **3D Rotation** a **3D Spin** kolem všech tří os a **Rotate around Y**), **Sprite Sheet Animation** (**Sheet Plays per Life** = kolikrát se celý list přehraje za život částice, **Start Position** 0–1, sloupce, řádky, smyčka a **Blend Frames**, které prolíná sousední snímky, takže flipbook s málo snímky neškube), **Turbulence**, **Collision**, **Sub Emitter**, **Trails** (ribbon stopa, délka, šířka, segmenty, šířka podél stopy; materiál se přepne do trail módu) a **Attractors** (přidá `GPUParticlesAttractorSphere3D` k emitoru, tlačítkem Add Attractor další). Karta Attractors má u každého attractoru sílu (záporná odpuzuje), útlum, směrovost, poloměr a polohu. Attractor působí na každý GPU emitor v dosahu, který má zapnuté **React to Attractors** (výchozí stav), tedy i na ostatní emitory efektu a efekty poblíž. Turbulence, Collision, Sub Emitter, Trails a Attractors jsou jen pro GPU emitory. Úhel a rotace spritu a animace sprite sheetu fungují jen s natočením **Particle Billboard**; s jiným natočením nebo s meshem na to karta upozorní. Odebrání vrátí hodnoty modulu do vypnutého stavu. Pokud GPU emitor používá vlastní particle `VisualShader`, procesní moduly se skryjí a logika se upravuje v Particle Logic.

Emitor bez particle materiálu nabídne v modulu Render **Create Particle Material** (unshaded, billboard, barva z částic). Emitor s vlastním shaderem (`ShaderMaterial`, např. ořez u hladiny ve vodních presetech) ukáže v kartě Render parametry shaderu jako řádky a tlačítko pro nový materiál nenabízí.

**Mizení u kamery:** řádek **Camera Fade** (režim Pixel Alpha) s hodnotami **Invisible at** a **Fully Visible from** nechá částice zmizet, když se přiblíží ke kameře. Kouř pak nezakryje celý obraz a ubude překreslování, které je u blízkých částic hlavní cenou. Preset karty Render **Fade near Camera** nastaví 0,25 m a 1,2 m.

**Osvětlení ze směru** vyžaduje normálovou mapu. Při jejím přiřazení generátor přepne materiál na Per-Pixel, takže třeba záblesk výstřelu nasvítí kouř ze správné strany. Na kartě Render můžeš doladit **Normal Strength**, **Backlight** (prosvítání zezadu) i **Emission Energy**. Per-pixel osvětlení průhledných částic je dražší než per-vertex.

**Distorze (tetelení vzduchu, rázová vlna):** menu **⋮** karty Render → **Distortion Material (Heat Haze / Shock Wave)** dá emitoru materiál, který ohýbá obraz za částicí. Síla ohybu sleduje průhlednost částice (Color/Alpha over Life), takže distorze s částicí nabíhá a mizí. Parametry: **Strength**, **Ring** (0 = čočka přes celý sprite pro horký vzduch, 1 = úzký prstenec u okraje pro rázovou vlnu, částici nech růst přes Scale over Life), **Shimmer** a **Shimmer Speed** (vlnění v čase). Materiál čte obraz scény, takže stojí jedno kopírování obrazu na snímek; průhledné věci za ním (kouř) v ohnutém obrazu nejsou. Krok jde vrátit přes Undo.

## Generátor textur v modulu Render

1. Vyber emitor a v modulu **Render** klikni na **Generate Texture...**. Pokud má barevná textura vedle sebe recept `.vfx.cfg`, generátor z něj obnoví nastavení.
2. V **Output → Maps** zvol **Color + Normal + Emission**. V záhlaví náhledu můžeš přepínat mezi mapami. Tahle volba náhledu nemění export.
3. **Glow threshold** určuje, které části budou svítit. U ohně a explozí se počítá přímo záření horkého plynu, takže vychladlý kouř nesvítí. U ostatních typů se vybírají světlá místa. **Emission energy** mění intenzitu na materiálu. Náhled i PNG zobrazují samotnou mapu.
4. Klikni na **Apply 3 Maps to Emitter**. Generátor spočítá všechny tři mapy ze stejných vzorků pro jeden snímek nebo celý atlas. Nastaví materiál, billboard, dělení atlasu a animaci. Zachová režim míchání, tint i soft particles. U vlastního shaderu použij **Export PNG** a přiřaď mapy jeho parametrům ručně.

Automatické uložení vytvoří vedle efektu ve složce `textures/` trojici `<efekt>_<emitor>.png`, `<efekt>_<emitor>_normal.png` a `<efekt>_<emitor>_emission.png`. Každá mapa má vlastní recept `.vfx.cfg`. U neuloženého efektu najdeš soubory v `res://vfx_textures/`. Další sada dostane volný název s číslem, například `_2`. Jedno **Undo** obnoví předchozí přiřazení i nastavení materiálu. PNG a recepty zůstanou na disku.

Pro povrchy bez vlastního světla je k dispozici **Color + Normal**. Generátor vytvoří barevnou a normálovou mapu ze stejného vzorku a přiřadí je společně přes **Apply Color + Normal**. U Bullet Hole na stopě Decal se tím zároveň odstraní případná původní emisivní mapa.

Můžeš také vybrat jen **Color**, **Normal** nebo **Emission** a použít **Apply to Emitter**. Samostatná normálová nebo emisivní mapa vyžaduje na emitoru barevnou texturu se stejným dělením. Při změně dělení samotné barevné textury se neodpovídající mapy vypnou. Export jednoho snímku pozastaví přehrávání na zvoleném čase. Při samostatném exportu můžeš přepsat starší soubor stejného kanálu. Undo obsah přepsaných souborů neobnovuje.

Rychlost animace sprite sheetu odpovídá tomu, jak Godot počítá snímky (`anim_speed` 1 přehraje celý sheet jednou za život částice): sheet s životním cyklem (exploze) se přehraje jednou za život, běžné smyčky ve své délce **Duration**. Změna **Frame rate** přepočítá délku podle počtu snímků a naopak. U starších receptů má přednost uložená délka. U **Debris Chunk** a **Underwater Bubble** dostane každá částice jeden náhodně zvolený snímek, který si ponechá po celý život.

## Časová osa

Záložka **Timeline** zobrazuje stopu pro každý emitor a událost: plný pruh je doba aktivity (emise), slabší pokračování doba, kdy částice ještě dožívají. Nekonečná stopa končí symbolem ∞. Přerušovaná čára **End** označuje konec efektu, červený playhead aktuální čas. Pruhy emitorů ukazují počet částic a životnost.

- **Lišta:** Play/Pause, Restart, Loop, čas, přichytávání (Snap), zoom a **Fit**.
- **Zoom a posun:** Ctrl/Cmd + kolečko nebo gesto zoomuje kolem kurzoru, Shift + kolečko, prostřední tlačítko nebo trackpad posouvá.
- **Scrub:** kliknutí nebo tažení v pravítku.
- **Načasování:** tažením pruhu se mění start, tažením pravého okraje délka. Krok 0,05 s, Shift přichytávání dočasně vypne. Dvojklik na pruh vrátí délku na výchozí chování.
- **Oko** stopu ztlumí (skryje; ukládá se a respektuje ji i hra), **S** ji sólově přehraje jen v náhledu.
- **Pravé tlačítko:** Duplicate, Rename, Visible, Solo in Preview, Reset Timing, Delete.
- **Zkratky** (s fokusem na časové ose): mezerník Play/Pause, Home Restart, F Fit, Delete smazat, Ctrl/Cmd+D duplikovat, H ztlumit, S solo. Mezerník, Home a F fungují i v 3D náhledu.
- Duplikát emitoru dostane vlastní process material, mesh, materiál i křivky (křivky a přechody CPU emitoru, křivka intenzity světla); textury a zvuky ze souborů zůstávají sdílené.
- Změny jdou přes Undo/Redo a náhled se řídí stejným načasováním jako hra. Délka smyčky náhledu je celá délka efektu.

## Události

**Add → Events** přidá k efektu časované události, které `ParticleEffect3D` přehrává spolu s emitory (v náhledu i ve hře):

| Událost | Uzel | Chování |
| --- | --- | --- |
| Light Flash | `OmniLight3D` (funguje i `SpotLight3D`) | intenzita sleduje křivku **Intensity over Time** během délky; délka 0 = trvale svítí; **Flicker** přidá mihotání |
| Sound | `AudioStreamPlayer3D` | přehraje se jednou ve svém čase; **Pitch Random** náhodně mění výšku |
| Camera Shake | `CameraShake3D` | otřese aktuální kamerou: náklon/otočení/převrácení a jemný posun (síla, délka, frekvence, max. rotace, max. posun, poloměr plné síly a útlumu) |
| Damage | `RadialDamage3D` | zraní vše, co má `take_damage()`: plné zranění do vnitřního poloměru, k vnějšímu klesá na nulu; krytí za překážkou zranění sníží nebo zastaví; fyzikální objekty odhodí |
| Decal | `Decal` | objeví se ve svém čase a během **Fade Out Part** zmizí; délka 0 = zůstane |
| Spawn Effect | `EffectSpawner3D` | ve svém čase přehraje jiný efekt nebo vytvoří scénu (gibs, hořící trosky, druhý výbuch) na místě stopy: počet, rozptyl v poloměru, u scén rychlost a rozptyl odhození ve směru +Y stopy |

| Beam | `EffectBeam3D` | pás mezi stopou a koncovým bodem, který se vždy natáčí ke kameře: elektrický oblouk, laser, stopa střely; během délky slábne (nebo podle křivky), délka 0 = svítí pořád |
| Splatter Decals | `SplatterDecals3D` | decaly tam, kam dopadnou kapky (krev za zásahem): paprsky v kuželu a decal na každém zasaženém povrchu |
| Screen Flash | `ScreenFlash3D` | krátký záblesk barvy přes celý obraz, slabší se vzdáleností od kamery |
| Trail | `Trail3D` (novinka Godotu 4.8) | souvislá stuha za letící hlavou: stopa střely, kouř za troskou, máchnutí čepelí, kroužící aura; během okna stopy kreslí, pak dobledne |

**Beam:** karta má začátek a konec, šířku, zúžení ke konci, barvu, jas, přepínač Additive, texturu podél paprsku (opakování na metr, rolování) a **Wobble** (vlnění do stran, vln na metr a rychlost; vysoká rychlost bliká jako elektřina). Ze hry se paprsek míří přes `effect.set_target_position(bod)`:

```gdscript
var fx := ParticleEffect3D.spawn(ZAP, level, Transform3D(Basis(), muzzle_position))
fx.set_target_position(hit_position)
```

**Splatter Decals:** nastav stejný směr a rozptyl jako emitoru kapek. Každý decal se objeví, až by tam kapka rychlostí **Drop Speed** doletěla, zůstane **Stays** sekund a zmizí. Funguje jen ve spuštěné hře (paprsky potřebují fyziku levelu). Najednou existuje nejvýš 64 takových decalů, starší uvolní místo.

**Screen Flash:** plná síla do **Full Strength Radius** od kamery, k **Fade Out Radius** slábne na nulu. V náhledu Particle se ukáže, při náhledu v Level editoru ne.

**Trail:** karta má části **Shape** (šířka, šířka a barva od hlavy k ocasu, natočení ke kameře), **Look** (barva, režim Add/Mix/Custom, vlastní materiál), **Length** (omezení délkou života nebo maximální délkou, délka segmentu, mapování textury) a **Flight**:

- **Start Position**, **Velocity**, **Gravity** a **Drag** jsou v prostoru efektu (+Y nahoru). Hlava letí po balistické dráze, odpor ji brzdí.
- **Spread** (kužel kolem rychlosti ve stupních) a **Speed Random** dávají každému přehrání jiný směr, **Seed** 0 = pokaždé jinak, jiné číslo = vždy stejně.
- **Orbit around Y** (°/s) točí hlavu kolem osy Y efektu: posunutá Start Position + orbit = máchnutí nebo kroužení.
- **Count (Copies)** pustí najednou až 32 kopií stopy (každá letí po svém, při orbitu rozložené po kruhu). Kopie jsou interní uzly, ve scéně je jen jedna stopa.
- **Fly to Target** letí rovně k bodu z `set_target_position()` rychlostí Velocity a tam se zastaví (stopa kulky); bez cíle letí podél Velocity.

**Create Textured Trail Material** vytvoří `ShaderMaterial` s texturou podél stopy, měkkými okraji, HDR jasem, rolováním, šumem, který stuhu trhá (kouř), a měkkým dotykem se stěnou. Trail3D přijme vlastní materiál jen v režimu Custom, tlačítko ho přepne samo. Dráhu letu ukazuje v náhledu tečkovaná čára (**View → Event Ranges & Trail Paths**). Efekt může obsahovat jen stopy, bez emitoru částic.

```gdscript
var tracer := ParticleEffect3D.spawn(TRACER, level, Transform3D(Basis(), muzzle_position))
tracer.set_target_position(hit_position)
```

Ve hře se rychlost a gravitace stopy násobí velikostí efektu (`effect_scale`, `spawn(..., scale)`), barva tónem (`tint`). Nepřetržitá stopa bez cíle (délka 0) se při vyřazení rozpočtem jen uspí jako smyčkové efekty.

**Spawn Effect:** scéna s kořenem `ParticleEffect3D` se přehraje ze zásobníku efektů (`ParticleEffect3D.spawn`) vedle tohoto efektu a s volbou **Use This Effect's Tint and Scale** převezme jeho barvu a velikost. Jiná scéna (např. `RigidBody3D` úlomek) se vytvoří jen ve spuštěné hře. V náhledu se vnořený efekt ukáže od chvíle, kdy událost nastane; při skoku časem za ni se nepřehraje.

**Zvuk exploze:** preset Explosion má prázdnou stopu **Sound**. Vyber ji a v kartě zvol audio soubor, nebo přetáhni audio soubor z FileSystemu přímo na stopu v seznamu emitorů. Přetažení mimo existující Sound stopu přidá novou Sound událost se jménem souboru.

**Damage** volá na zasaženém uzlu (nebo jeho rodiči) metodu `take_damage` s tolika parametry, kolik jich přijímá: `(amount)`, `(amount, hit_position)` nebo `(amount, hit_position, hit_direction)`. Funguje tak pro hráče, NPC i předměty bez úprav kódu. Postava s více kolizemi nebo hitboxy dostane zranění jen jednou. Krytí: z místa výbuchu jde 9 paprsků na střed a rohy cíle (vrstvy **Cover Layers**). Plně schovaný cíl nedostane nic, částečně krytý poměrnou část (např. 4 z 9 paprsků = 44 %). V editoru a v náhledu se nikomu zranění nedává. Preset Explosion obsahuje Damage 90 (plné do 2 m, nula v 7 m).

Dosah Damage (červeně) a Camera Shake (modře) je vidět jako kruhy: vnitřní plná síla, vnější útlum. V náhledu je zapíná **View → Damage & Shake Radius** (výchozí zapnuto, vybraná událost svítí víc), v Level editoru jsou vidět jako gizmo.

Otřes kamery funguje v náhledu i ve hře bez úprav herního kódu. Engine ho přidává ke kameře jako samostatný posun pohledu (`Camera3D.add_shake_offset`), takže nepřepisuje rotaci, kterou nastavuje skript hráče, a sčítá se s pohupováním hlavy nebo zpětným rázem. **Strength** je 0–1 (trauma), plnou sílu má kamera do **Full Strength Radius**, k **Fade Out Radius** plynule slábne. Pokud efekt startuje současně s levelem a kamera ještě není aktivní, otřes na ni až 0,5 s počká. Signál `shake_started(intensity)` lze napojit na další odezvu ve hře (vibrace ovladače).

Události mají v zásobníku vlastní kartu (čas, délka a vlastnosti) a v časové ose žlutou stopu. Světla a decaly efekt animuje přes intenzitu a průhlednost, takže viditelnost dál slouží jako přepínač ztlumení. Presety Explosion, Muzzle Flash a Bullet Impact (Metal) obsahují záblesk světla, Explosion i otřes kamery a Fire trvalé mihotavé světlo.

Načasování se ukládá jako metadata emitoru (`particle_effect_delay`, `particle_effect_duration`).

## FPS presety

**Library → Fire** používá pro stopu **Flames** jedinou částici. V generátoru je u typu **Fire** volba **Fire bed**. Když je zapnutá, jazyky ohně stoupají uvnitř textury a poslední snímek animace navazuje na první. Pro širší oheň uprav **Width** nebo velikost plochy v modulu Renderer. Výšku kouře a počet uhlíků upravíš zvlášť ve stopách **Smoke** a **Embers**. Uložené scény si ponechají své nastavení i textury.

Presety jsou v menu **Library**, v panelu knihovny a v **New → FPS Presets**, seskupené do kategorií. „Kolize“ znamená zapnutý modul Collision (ve hře se částice odrážejí od stěn levelu), „zvuk“ prázdnou stopu Sound pro vlastní soubor.

| Kategorie | Preset | Obsah |
| --- | --- | --- |
| Weapons | Muzzle Flash | záblesk, plamenné jazyky, jiskry a kouř (směr −Z) |
| Weapons | Bullet Tracer | jeden rychlý zářící pruh podél −Z (spawn u ústí hlavně) |
| Impacts | Bullet Impact (Concrete) | šedý prach, odštípnutý beton a drobné odrážející se úlomky |
| Impacts | Bullet Impact (Metal) | krátká sprška jisker a promáčknutý kov s odkrytým lemem |
| Impacts | Bullet Impact (Wood) | rozštěpená vlákna, prach a rotující třísky |
| Impacts | Bullet Impact (Brick) | terakotový prach, rozdrobený okraj a větší úlomky |
| Impacts | Bullet Impact (Plaster) | odloupnutá omítka, jemný světlý prach a drobná drť |
| Impacts | Bullet Impact (Stone) | kompaktní kamenný kráter, málo prachu, krátké jiskry |
| Impacts | Blood Hit | krvavá mlha, kapky (směr +Z) a krvavý decal na zdi za zásahem (do 2 m) |
| Impacts | Glass Shatter | střepy, které se točí a odrážejí od podlahy (kolize), záblesky, zvuk; tabule čelem k +Z |
| Impacts | Water Splash | sloupec kapek, mlha a plochý kruh na hladině (+Y), zvuk |
| Explosions & Fire | Explosion | záblesk s měkkým přechodem u země, ohnivá koule (sheet 8×8), jiskry s kolizí, rázová vlna podél povrchu, kouř, decal spáleniny (20 s), světlo, otřes, zvuk, zranění |
| Explosions & Fire | Fire | ukotvený plamen (8×8 snímků, 30 fps), žhavé uhlíky, jemný kouř a mihotavé světlo |
| Explosions & Fire | Smoke Grenade | hustá kouřová clona na 8 s, která vyplní místnost a drží se od stěn (kolize), zvuk |
| Explosions & Fire | Signal Flare | červené jádro, jiskry s kolizí, červený kouř, mihotavé světlo, zvuk |
| Explosions & Fire | Water Explosion | výbuch prorážející hladinu (+Y, počátek na hladině): sloup bílé vody (svislé billboardy, které rostou odspodu a padají zpět), sprška kapek, mlha, pěna na hladině, vlna, otřes, slot na zvuk |
| Explosions & Fire | Underwater Explosion | výbuch pod vodou: záblesk a světlo, plynová bublina, která se rozepne a splaskne, stoupající bubliny, otřes |
| Environment | Smoke Plume | souvislý sloup kouře z 80 průsvitných částic, víření zesiluje během stoupání |
| Environment | Steam Leak | proud páry podél +Z s turbulencí, zvuk |
| Environment | Electric Sparks | opakované modré jiskry s kolizí, elektrický oblouk, blikající světlo, zvuk |
| Environment | Dust Puff (Landing) | plochý prstenec prachu po zemi (dopad, těžký krok) |
| Environment | Ambient Dust | pomalu poletující prach v prostoru 6 × 3 × 6 m |
| Weapons | Tracer (Trail to Target) | zářící pruh, který letí od hlavně k bodu zásahu a tam se zastaví (`set_target_position`) |
| Weapons | Melee Swing | máchnutí čepelí (páčidlo, nůž) kolem +Y efektu za 0,22 s; rovinu určuje otočení efektu |
| Explosions & Fire | Debris Trails | osm hořících kusů z výbuchu, každý s ohnivou hlavou a roztrhaným kouřem, padají s gravitací |
| Environment | Energy Swirl | nepřetržitá aura ze stop kroužících ve dvou prstencích s měkkým světlem (pickupy, nabíječky, teleporty) |

Preset Rocket Trail má navíc stopu **ExhaustRibbon** (horký pás výfuku za raketou).

### Zásahy do povrchů

- **Celý efekt** vyber v **Library → Impacts → Bullet Impact** podle materiálu. Každý ze šesti presetů obsahuje vlastní částice a dvojici map 512 × 512 px. Náhled knihovny ukáže místo zásahu po odeznění záblesku. Pomocná plocha pod decalem existuje pouze v náhledu.
- **Samotnou díru** změníš na stopě **Decal → Bullet Hole Surface...**. Vyber materiál, zkontroluj náhled a stiskni **Apply Color + Normal**. U prázdného decalu s výchozí velikostí se šířka upraví na 10,5 cm pro kov a 15 cm pro ostatní povrchy. Vlastní velikost zůstane zachovaná. Změnu vrátíš jedním Undo. Prach a úlomky ostatních stop se tím nemění.
- **Generate Decal Texture...** znovu otevře uložený recept. V **Effect → Surface** vybereš materiál. Volba načte jeho barvy a parametry poškození. **Seed** mění tvar, **Depth** hloubku, **Surface detail** strukturu povrchu a **Glancing hit** s **Rotation** protažení a směr zásahu. **Cracks** je ve výchozím stavu na nule. Starší recepty si uchovávají uložené hodnoty, takže u nich nastav **Cracks** na 0 a mapy znovu přiřaď.
- **Auto** v náhledu generátoru ukazuje decaly na šedém podkladu a světelné efekty na černém. Podklad se do PNG neukládá. Záblesky a spáleniny v nových presetech mají vypnuté paprsky. V generátoru je můžeš přidat přes **Rays** nebo **Blast streaks**.

Decaly v presetech promítají podél své osy −Y (u zásahů do povrchu s normálou +Y), díry po kulkách zůstanou 12 s, spálenina 20 s, krev 15 s a pak se rozplynou. Efekt žije, dokud decal nezmizí, takže se do zásobníku (pooling) vrátí až potom.

Presety si spočítají `visibility_aabb` podle rychlosti, gravitace a doby života (pád jen ve směru gravitace), místo jednotné krychle 16 m. Aditivní emitory se neřadí podle hloubky (`DRAW_ORDER_INDEX`), řazení platí jen pro průhledné.

Textury presetů vytvoří generátor do `res://vfx_textures/` a vedle nich uloží recepty. Existující soubor se znovu použije, takže presety sdílí např. `smoke_soft_life_v2.png` a další vytvoření je rychlé. Vlastní úprava takové textury se projeví ve všech efektech, které ji používají.

## Spuštění efektu ze hry

Kořen efektu `ParticleEffect3D` je runtime uzel enginu:

- `autoplay` přehraje efekt při vstupu do scény ve spuštěné hře, `looping` konečný efekt opakuje, `auto_free` ho po dokončení uvolní.
- `play()`, `stop()` (nové částice přestanou vznikat, existující dožijí) a signál `finished`. Po `stop()` už nenastanou události, které ještě nezačaly (zvuk, otřes, zranění, spawn, světlo nebo decal); trvale svítící světlo a trvalý decal zhasnou spolu s posledními částicemi.
- `paused = true` efekt zastaví na místě (časová osa, částice i zvuky), `false` pokračuje. `speed_scale` zrychluje nebo zpomaluje celý efekt včetně částic.
- `ParticleEffect3D.spawn(scene, parent, transform)` vytvoří, umístí a přehraje jednorázový efekt a po dokončení ho uvolní:

```gdscript
const IMPACT = preload("res://effects/bullet_impact.tscn")

func _on_hit(position: Vector3, normal: Vector3) -> void:
    # Presety dopadu míří podél +Y; otoč +Y do normály povrchu.
    var basis := Basis(Quaternion(Vector3.UP, normal.normalized()))
    ParticleEffect3D.spawn(IMPACT, get_tree().current_scene, Transform3D(basis, position))
```


### Recyklace efektů (pooling)

`ParticleEffect3D.spawn()` dohrané efekty neruší, ale vrací je do zásobníku podle scény a další `spawn()` stejné scény je použije znovu (nejvýš 64 čekajících na scénu). Rychlá palba tak nevytváří novou instanci scény a nové buffery částic pro každý výstřel. Na efektu Explosion je znovupoužití ~0,09 ms oproti ~0,14 ms za nový efekt (bez GPU části, kterou headless test nezměří).

- `ParticleEffect3D.prewarm(IMPACT, get_tree().current_scene, 16)` při načtení levelu vytvoří efekty dopředu, takže ani první výstřely nic nevytvářejí.
- Připojení na signál `finished` platí jen pro jedno použití; při návratu do zásobníku se odpojí (kromě `CONNECT_PERSIST`).
- `ParticleEffect3D.clear_pool()` zásobník uvolní (např. při změně levelu; efekty pod uvolněnou scénou zmizí s ní).

### Tabulka zásahů podle materiálu (`ParticleImpactTable`)

V nabídce **Library → Impacts → Create Impact Table...** zvol nový název, například `res://impact_table.tres`. Vedle tabulky vznikne stejnojmenná složka se šesti scénami. Volba **Include Preset Sounds** určuje, zda se připojí zvuky presetů. Existující tabulku ani složku příkaz nepřepíše. Nové verze sdílených textur mají příponu `_v2`, aby nepřepsaly dřívější úpravy. Již uložené scény si ponechají svoje původní odkazy.

Tabulku přiřaď zbrani do proměnné `impacts` v ukázce níže. Na kolideru nebo jeho rodiči nastav metadata `surface` na `concrete`, `metal`, `wood`, `brick`, `plaster` nebo `stone`. Bez rozpoznaného povrchu se použije beton. U dřeva můžeš vypnout `random_roll` na tabulce, pokud chceš zachovat orientaci vláken.

Resource, který přiřadí povrchu efekt: v Inspectoru slovník `effects` (název povrchu → scéna efektu) a `default_effect` pro ostatní povrchy. Zbraň pak jen předá výsledek raycastu:

```gdscript
@export var impacts: ParticleImpactTable

func _fire(query: PhysicsRayQueryParameters3D) -> void:
    var hit := get_world_3d().direct_space_state.intersect_ray(query)
    if hit:
        impacts.spawn_from_hit(get_tree().current_scene, hit)
```

Povrch se hledá v tomto pořadí: metadata `surface` na kolideru nebo na jednom z jeho 3 nejbližších předků → metadata `surface` na jeho `PhysicsMaterial`, jinak název (`resource_name`) materiálu → skupina uzlu pojmenovaná jako klíč tabulky → `default_effect`. Velikost písmen nerozhoduje. Efekt míří +Y do normály povrchu (tak jsou postavené presety zásahů), `random_roll` ho náhodně pootočí kolem normály a `surface_offset` ho odsune od povrchu.

### Rozpočet a vzdálenost

- **Project Settings → `rendering/particle_effects/max_active_effects`** (výchozí 96, 0 = bez limitu): kolik efektů hraje zároveň. Když je plno, nový efekt ukončí nejstarší hrající efekt s nejnižší prioritou, která není vyšší než jeho vlastní (`priority`). Mají-li všechny hrající efekty vyšší prioritu, nový se nepřehraje. Smyčkový nebo nepřetržitý efekt (oheň, pára), který takto přišel o místo, není ztracený: počká a rozjede se znovu, jakmile se místo uvolní.
- **`cull_distance`** na efektu (0 = vždy): dál od kamery se efekt nepřehraje. Nepřehraný efekt vyšle `finished` v dalším snímku a vrátí se do zásobníku. Smyčkový nebo nepřetržitý efekt kontroluje vzdálenost každou půl sekundu a rozjede se, až se kamera přiblíží; `stop()` čekající efekt ukončí hned.
- **`lod_distance`** a **`lod_amount`** na efektu: dál od kamery než `lod_distance` vypouští GPU emitory méně částic, ve dvojnásobné vzdálenosti jen podíl `lod_amount` (výchozí 0,35). U dlouhých efektů se přepočítává každou půl sekundu.
- **Project Settings → `rendering/particle_effects/amount_scale`** (0,05–1, výchozí 1): podíl částic všech efektů, tedy volba kvality částic do nastavení hry (`ProjectSettings.set_setting(...)`, platí od dalšího přehrání). Emitory s méně než 8 částicemi (záblesk, jeden prstenec) se nekrátí.
- Efekty s událostí poškození (`RadialDamage3D`) hrají vždy, protože jde o hratelnost.
- `ParticleEffect3D.get_active_effect_count()` vrátí počet hrajících efektů.

### Příprava levelu (`ParticleLevelSetup`)

Uzel, který se vloží do levelu. Při startu hry (ne v editoru) napeče kolizi částic celého levelu (`prepare_collision`, `collision_mask`) a naplní zásobníky efektů z `prewarm_effects` a ze všech efektů přiřazené `impact_table` (`prewarm_count` instancí na scénu, `effects_per_frame` scén za snímek). Po naplnění vyšle `setup_finished`.

### Efekty připojené ke zbrani

`ParticleEffect3D.spawn_attached(MUZZLE, $Muzzle, Transform3D())` přehraje efekt jako potomka uzlu (např. `Marker3D` na hlavni) s lokální transformací a zapne `local_space`, takže emitory simulují v prostoru efektu (`local_coords`) a záblesk i jiskry se při otáčení kamery neopožďují. `local_space` jde zapnout i ručně na kořeni efektu. Emitor se zapnutým **Stay in World when Attached** (karta Emitter) si nechá vlastní nastavení prostoru, takže záblesk drží na hlavni a kouř téhož efektu zůstane ve světě.

### Směr dopadu, varianty a rychlost zdroje

- **Směr střely:** `impacts.spawn(parent, position, normal, collider, Color.WHITE, 1.0, shot_direction)` (a stejně `spawn_from_hit(..., shot_direction)`) nakloní emitory efektu od normály k odrazu střely podle **`reflect_amount`** tabulky (0 = kolmo ze zdi, 1 = zrcadlově, výchozí 0,5). Efekt sám a jeho decal zůstávají na normále, úlomky nikdy neletí plošeji než asi 25° nad povrchem. Totéž dělá `effect.set_emission_direction(směr)` u jakéhokoli efektu.
- **Varianty:** slovník **`variants`** tabulky (povrch → pole scén) přidá povrchu další podoby; vybírá se náhodně mezi efektem z `effects` a variantami. Předehřátí přes `ParticleLevelSetup` počítá i s nimi.
- **Rychlost zdroje:** `effect.set_inherited_velocity(rychlost)` po `spawn()` předá efektu rychlost toho, z čeho vznikl (letící předmět, běžící postava). GPU emitory s **Inherit Velocity** nad nulou (karta Initial Velocity) přidají svůj díl částicím. Tabulka zásahů to dělá sama: zásah do pohybujícího se `RigidBody3D` předá efektu rychlost zasaženého bodu včetně rotace (`get_velocity_at_position`, Godot 4.8), takže úlomky letí s předmětem. Vypíná to **`inherit_body_velocity`** tabulky; spící a zmrazená tělesa nedávají nic.

### Parametry efektu

Jeden efekt pro slabý i silný výbuch: `effect.set_parameter("power", 0.4)` hned po `spawn()` nebo `play()`. Stopa si v kartě Emitter v řádku **Parameter Links** napojí vlastnosti na parametr (vlastnost → jméno parametru) a vlastnost se hodnotou parametru násobí. Vlastnost procesního materiálu se píše s `process/` na začátku:

| Klíč | Hodnota | Význam |
| --- | --- | --- |
| `amount_ratio` | `power` | podíl vypuštěných částic |
| `process/initial_velocity_max` | `power` | nejvyšší počáteční rychlost |
| `process/scale_max` | `size` | největší velikost částice |

Parametr, který hra nenastaví, má hodnotu z vlastnosti `parameters` kořene efektu, jinak 1. Efekt ze zásobníku začíná znovu s výchozími hodnotami. Jas světel řídí události efektu, ten parametrem měnit nejde. Náhled v editoru hraje vždy s hodnotou 1.

### Vítr

`ParticleLevelSetup` má vlastnost **`wind`** (zrychlení ve světě, např. `(1.5, 0, 0)`); totéž nastaví `ParticleEffect3D.set_wind(vektor)`. Vítr působí jen na emitory, které mají v kartě Forces **Wind Influence** nad nulou (kouř 1, jiskry 0,2, těžké úlomky 0), a to ve spuštěné hře od dalšího přehrání efektu. Náhled v editoru je bez větru.

### Barva a velikost při spuštění

Jeden efekt může posloužit pro víc situací: `ParticleEffect3D.spawn(scene, parent, transform, tint, scale)` (a stejně `spawn_attached`) přehraje efekt s barvou a velikostí jen pro toto přehrání.

```gdscript
ParticleEffect3D.spawn(BLOOD, level, xform, Color(0.9, 0.85, 0.2))   # žlutá krev
ParticleEffect3D.spawn(EXPLOSION, level, xform, Color.WHITE, 2.0)     # velký výbuch (barel)
```

- **`tint`** násobí barvu emitorů (`color` procesního materiálu nebo CPU emitoru, tedy i barevné přechody), `light_color` světel a barvu decalů. Průhlednost animují události, ta se nemění.
- **`effect_scale`** násobí velikost částic, počáteční rychlost, gravitaci a zrychlení, rozměry tvaru vypouštění, `visibility_aabb` a velikost kolize, dosah světel, velikost decalů a poloměry `CameraShake3D` a `RadialDamage3D`. Životnost a časování zůstávají.
- Stejné vlastnosti `tint` a `effect_scale` má i kořen efektu; argumenty `spawn()` je pro dané přehrání násobí.
- Hodnoty se nastaví v `play()` jen ve spuštěné hře, a to na lokálních kopiích procesních materiálů, takže sdílené materiály ani ostatní instance se nezmění. Původní hodnoty si uzly pamatují a efekt z poolu přehraný znovu bez argumentů vypadá jako autorský. Editor ukazuje vždy autorský vzhled.
- `ParticleImpactTable` má volitelné slovníky `tints` a `scales` (povrch → barva / násobek), např. jeden efekt krve se žlutou barvou pro povrch `insect`; `spawn()` a `spawn_from_hit()` berou navíc vlastní `tint` a `scale`.

## Particle Logic

**Convert to Shader Code** převede moduly vybraného GPU emitoru na ekvivalentní particle shader (`ShaderMaterial`, vzhled zůstane stejný) a otevře jeho kód přímo v záložce **Particle Logic** (stejný editor kódu jako Godotův Shader Editor, se zvýrazněním a kontrolou chyb). Změny kódu se projeví v náhledu hned. Převod jde vrátit přes Undo; pokud renderer kód neposkytne, emitor zůstane beze změny.

Tlačítko **Create Node Graph** změní procesní materiál vybraného GPU emitoru na nativní `VisualShader` v režimu `particles` a zobrazí jeho graf v záložce **Particle Logic**. Nahrazení materiálu se nejprve potvrdí a jde vrátit přes Undo. Graf se upravuje přímo v této záložce (bez otevírání Godotova Shader Editoru); pro víc místa použij maximalizaci nebo samostatné okno. `VisualShader` je výpočet jednoho emitoru, neřídí hierarchii ani načasování efektu. CPU particles shaderový graf nemají.

## Kolize částic se stěnami

GPU částice samy o sobě nenarážejí na fyzikální tělesa, jen na kolizní uzly částic (`GPUParticlesCollision*`). `ParticleEffect3D` to ve hře řeší automaticky: když se přehraje, najde statickou fyzikální kolizi kolem sebe (`StaticBody3D`, včetně kolizí UniBuilderu, a CSG) a na pozadí z ní napeče dočasný `GPUParticlesCollisionSDF3D`. Žádné kolizní boxy do místností přidávat nemusíš.

1. Emitoru, který se má odrážet (např. **Smoke**), zapni modul **Collision** (+ Module → Collision). Kolize platí jen pro emitory s tímto modulem. **Mode** Rigid, **Bounce** u kouře nízko (0–0,2), **Friction** 0,1–0,5. **Particle Size** (`collision_base_size`) je poloměr kolizní koule: částice se zastaví právě v této vzdálenosti od povrchu. Při zapnutí modulu se nastaví na čtvrtinu velikosti vykreslené částice (mesh × průměrné Scale), např. jiskra 0,18 m → 0,05 m, obláček kouře 2,4 m → 0,6 m. Když je hodnota moc velká (částice „visí ve vzduchu“) nebo moc malá (zapadají do stěn), karta to oranžově hlásí a tlačítko **Fit Particle Size** ji srovná.
2. Odraz vyladíš v náhledu přes **View → Collision Test Walls**.
3. Ve hře to funguje samo. Kořen efektu má skupinu **Level Collision**: `collide_with_level` (výchozí zapnuto) a `level_collision_mask` (fyzikální vrstvy stěn, výchozí 1).

Jak to funguje:
- **Sdílená kolize celého levelu.** První efekt s kolizí ve hře spustí na pozadí pečení celého levelu (všechna StaticBody3D a CSG s kolizí ve vrstvách `level_collision_mask`) do dlaždic 20 m (jádro 16 m + 2 m překryv, 128³, buňka ~0,16 m, takže i podlaha nebo stěna silná 0,2 m má uvnitř aspoň jednu buňku). Dlaždice jsou uzly `LevelParticleCollision/Tile` pod scénou levelu a platí pro všechny efekty najednou. Jakmile jsou hotové (testovací level ~230 ms na pozadí), další efekty, včetně zásahů kulek, žádnou vlastní kolizi nepočítají (~0,03 ms na efekt). Aby byla hotová už před první střelbou, zavolej při načtení levelu `ParticleEffect3D.prepare_level_collision(level_root)`.
- **Dokud se level peče**, efekt si spočítá vlastní kolizi jen pro svou oblast (nejvýš 20 m kolem efektu, rozlišení podle velikosti, ~10–20 ms), takže platí i pro úplně první výbuch. Efekt přehraný znovu na stejném místě ji vezme z cache.
- Hráč, postavy, RigidBody3D a pohyblivé plošiny (`AnimatableBody3D`: výtahy, dveře) se nepečou. Když se geometrie levelu změní za běhu, zavolej `ParticleEffect3D.clear_level_collision_cache()` (další efekt level napeče znovu).

Kolize platí pro každý GPU emitor, který ji používá: modul Collision (`ParticleProcessMaterial.collision_mode`) i vlastní shader nebo Visual Shader, který čte `COLLIDED` (např. po Convert to Shader Code). CPUParticles3D kolize v Godotu neumí.

Pevná slupka za plochou se počítá jen od plochy nejbližší dané buňce SDF. Dřív měla slupku každá plocha zvlášť a slupka spodní strany tenké podlahy (nebo vnější strany tenké stěny) prorazila do místnosti, takže úlomky zůstávaly viset ve vzduchu nad podlahou a před stěnami. Geometrie tenčí než jedna buňka (u dlaždic levelu ~0,16 m) nemá uvnitř žádnou buňku a částice jí mohou projít.

Reakce na kolizi (Collision Rigid) brzdí jen částice, které se do povrchu pohybují. V původním Godotu přišla částice, která se povrchu jen dotýkala, o rychlost i tehdy, když od něj odlétala, a tření ji brzdilo v každém kroku. Úlomky, které vznikají přímo na stěně, proto pomalu klouzaly po stěně dolů jako papír.

Rychlé částice (jiskry) by mezi dvěma kroky simulace přeskočily tenkou stěnu. Efekt proto emitorům s kolizí zvýší `fixed_fps` tak, aby se částice za krok posunula méně než o tloušťku kolize plus svou velikost (nejvýš 240 kroků za sekundu); totéž dělá náhled. Rychlost se odhaduje z Initial Velocity, gravitace a zrychlení.

**Náhled v Level editoru:** když v levelu vybereš uzel `ParticleEffect3D`, v liště 3D viewportu se objeví **Preview Effect** (▶) a Stop. Efekt se přehraje přímo v levelu včetně světel, zvuku a otřesu a částice narážejí do geometrie levelu přes stejné sdílené dlaždice jako ve hře. Dlaždice se přepečou jen tehdy, když se změnila statická kolize. Náhled scénu nemění: po dohrání, po Stop i před uložením vrátí energii světel, průhlednost decalů, `fixed_fps` a `emitting` emitorů. Zranění se v editoru nepočítá.

Volitelně: tlačítko **Add Collision to Level** v kartě Collision přidá do levelu trvalý uzel `ParticleCollision` napečený z meshů, trvalou kolizi uloženou ve scéně (např. pro samostatné GPUParticles3D mimo `ParticleEffect3D`); pro efekty už není potřeba. Data se uloží vedle levelu (`<level>.ParticleCollision_data.exr`), level pak ulož.

## 3D náhled a simulace

Náhled simuluje izolovanou kopii celé hierarchie efektu ve vlastním `SubViewport` s vlastním prostředím, světly, kamerou a mřížkou. Chybějící draw mesh nebo process material doplní pouze náhledová kopie.

- Levé nebo pravé tažení myší otáčí kameru, prostřední tažení posouvá a kolečko přibližuje. **Reset View** (nebo klávesa F) efekt znovu orámuje. Rámuje se podle toho, kde částice opravdu jsou (oblast emise, kužel Direction/Spread, dolet průměrnou rychlostí za ~0,3 s, gravitace a velikost částice), ne podle Visibility AABB, který je kvůli ořezávání mnohem větší. Zásah kulky je tak ~2 m od kamery místo ~13 m.
- **View → Overdraw** ukáže, kde se průhledné plochy vrství přes sebe (světlejší = víc vrstev), tedy kde efekt stojí nejvíc výkonu. **View → Move Effect (Circle)** vozí efekt při přehrávání po kružnici o poloměru 1,5 m (jedno kolo za 3 s), aby šly ladit stopy, Local Space, Stay in World a zděděná rychlost u pohyblivého zdroje.
- Menu **View**: prostředí **Studio**, **Daylight**, **Night**, **Interior** (pozadí a světla pro kontrolu efektu v různých podmínkách) a přepínače **Grid**, **Glow (Bloom)**, **Emitter Bounds** (žlutý obrys `visibility_aabb` vybraného emitoru), **Floor** (viditelná podlaha, výchozí vypnuto), **Damage & Shake Radius** (kruhy dosahu, výchozí zapnuto), **Sound** a **Camera Shake** (přehrávání zvuku a otřes kamery v náhledu, výchozí zapnuto; vypnutí platí jen pro náhled, efekt se nemění) a **Collision Test Walls** (kolizní podlaha a tři průhledné stěny pro ladění modulu Collision).
- Statistiky v transportu: viditelné stopy, maximum částic, draw cally a trojúhelníky náhledu.
- **Play/Pause**, **Restart**, časový posuvník, **Speed** a **Loop** ovládají simulaci. Posun na jiný čas restartuje efekt a přehraje ho dopředu (`ParticleEffect3D.seek`); jde o přiblížení, ne přesnou rekonstrukci stavu.
- Změna načasování na časové ose zachová polohu kamery.

## Současné hranice a další práce

- Šířky hlavních panelů se ukládají do rozvržení editoru.
- Nové UI (zásobník modulů, časová osa 2.0, události, presety modulů, náhled 2.0) je ověřeno headless testy v dočasném projektu, ne zatím ručně v GUI. Převod na shader kód headless renderer neumí (vrací prázdný kód); v GUI je potřeba ho ověřit ručně.
- Náhled kopíruje podstrom efektu; kolizní nebo attractor uzly mimo efekt se do simulace nepřidají.
- Presety dopadu míří podél +Y (normála povrchu), krev podél +Z a muzzle flash podél −Z.

## VFX Texture Generator

Generátor je samostatný modul `engine/editor/fps_studio/vfx_texture_generator.cpp` bez závislosti na editoru. Plugin ho obaluje do `Image` a vykresluje po řádcích přes `WorkerThreadPool`. `SCsub` tento jediný soubor kompiluje vždy s `-O3`, protože vývojový build jinak používá `-O0` a generátor by byl 6–8× pomalejší. Náhled se počítá asynchronně: editor spustí skupinu řádků a v `NOTIFICATION_PROCESS` jen zjišťuje, zda je hotová; mezitím čeká pouze nejnovější požadavek. Při přehrávání se rozlišení náhledu přizpůsobuje času výpočtu (128–256 px), po zastavení nebo úpravě hodnoty se nejprve ukáže draft a poté se překreslí v plné kvalitě až do 512 px. Také **Show Sheet** počítá dlaždice na pozadí s limitem 512 px na delší stranu náhledu. Přepnutí náhledu ani zobrazení masky nemění již exportovaný soubor. **Export PNG** a **Apply to Emitter** počítají plné rozlišení synchronně. Vypnutý post-processing se přeskočí. Stejný zdroj lze přeložit i mimo engine jako malý nástroj a referenční obrázky tak lze vykreslit bez GUI.

### Vykreslování

- **Fire, Smoke, Cloud, Explosion a Explosion Ring** jsou objemová média. Paprsek prochází 3D polem hustoty a teploty. Útlum je počítán podle Beer–Lambertova zákona, emise podle teploty (rampa saze → barva A → barva B → bílé jádro), rozptyl s krátkým stínovým paprskem ke klíčovému světlu a výsledek prochází exponenciálním tone mapperem. Tvar vytváří vlastní 3D gradientní šum, billow turbulence (zaoblené „květákové“ chuchvalce) a domain warping. Doména šumu je pootočená mimo osy mřížky, aby obrysy nepůsobily hranatě.
- **Flame curl** u ohně ohýbá a rozděluje jazyky plamene. **Internal glow** u obou typů explozí prosvětluje záhyby mezi chladnějšími částmi. **Edge erosion** u objemového kouře rozrušuje okraje a mění rychlost stoupání středu vůči okraji.
- **Output → Maps → Normal** u objemových typů odvozuje normály z hloubky vážené viditelností. U **Soft Smoke** používá přímo sklon povrchu obláčků, u decalů výškové pole a u vzorů jas. Při zapnutém **Seamless Tiling** bere výpočet sklonu v úvahu i sousedy z protilehlého okraje. Zbývající typy používají zpracovanou alfu. **Normal strength** řídí sílu sklonu.
- Exploze mají parametr **Life cycle**. Ve sprite sheetu exploze během animace expanduje, chladne a mění se v kouř; u samostatné textury tento průběh řídí posuvník času.
- Energetické efekty (Spark, Lightning, Electric Burst, Muzzle Flash / Flare, Energy Ring, Shockwave, Magic Circle, Bokeh, Plasma Sun) se počítají analyticky jako HDR emise a prochází stejným tone mapperem. Proto mají měkký fotografický přechod místo plochých barevných pásů. Blesky jsou fraktální polyline z midpoint displacement s větvemi.
- Caustics a Noise jsou vzory podporující skutečně bezešvé dlaždicování (periodický šum a periodické Voronoi buňky).
- Emisivní světlo zvyšuje alfu, takže textura s běžným alpha blendingem vypadá na černém pozadí stejně jako aditivní výsledek.
- **Debris Chunk** (kategorie Shapes) je osvětlený úlomek kamene, betonu nebo cihly: nepravidelný mnohoúhelník se zkosenými hranami, hřbetem, který rozdělí horní plochu na dvě fasety, a zrnitým povrchem. Ve sprite sheetu má každý snímek vlastní variantu úlomku i při dělení 8×8. Preset Bullet Impact používá list 4×4 `debris_chunk.png` s náhodným snímkem pro každou částici (Anim Offset 0–1, Anim Speed 0). Barvu úlomků mění barva částic (Color).
- **Water Splash** používá pro každou variantu jeden řádek. V **Layout → Splash sheet** určují **Frames per splash** počet sloupců a **Variants** počet řádků, výchozí rozložení je 8×4. Delší strana atlasu vychází z **Resolution**, rozměry se zaokrouhlí dolů na celé čtvercové snímky. Pevná rozložení 4×4 a 8×8 nastaví oba počty podle zvolené mřížky. Pozastav náhled na požadovaném řádku a klikni na **Apply to Emitter**. Běžný emitor přehraje zvolený řádek jednou za život částice.
- **Water Plume** (Shapes, typ 25) je sloup vody po výbuchu z boku: hustá pěnivá voda se svislými pruhy, nahoře koruna z bobulí vody a sprej kapek, spodek měkce mizí. Statický obrázek, růst a pád dělají částice (preset Water Explosion). Alfa je voda, barva její světlo od stinné k osvětlené straně.
- **Underwater Bubble** (Shapes, typ 27) vytváří průhlednou vzduchovou bublinu s krátkými odlesky. **Rim width** nastavuje tloušťku obou oblouků (výchozí 0,09), **Light angle** směr světla a **Body** krytí středu. Při výstupu do mřížky 4 × 4 vybere každá částice jeden ze 16 tvarů. Nové textury bublin se importují beze ztrát, aby se u průhledných okrajů neobjevovaly čtverečky. Pro rozostřená světla slouží **Bokeh** (typ 11).
- **Foam** (Shapes, typ 26) je pěna na hladině shora: skvrna nebo prstenec (**Ring**) bublinek s roztrhaným okrajem, dírami a volitelnými paprsky do stran. Položí se naplocho a nechá rozlévat a mizet.
- **Soft Smoke (Particles)** je rychlý 2D typ pro kouř z částic: nemá ostrou siluetu, průhlednost plynule slábne od středu, šum ho trhá na cáry a **Inner billows** přidávají osvětlené chuchvalce uvnitř, takže nepůsobí jako rozmazaná skvrna. Parametr **Life cycle** ve sprite sheetu udělá flipbook přes život částice (obláček mírně naroste, rozpadne se na cáry a zřídne), jak to dělají kouřové flipbooky v UE5. Objemový typ Smoke má výraznější vlastní stíny, měkkost okrajů se dá upravit přes **Edge softness** a **Edge erosion**.
- Kouř v presetech je nastavený podle Source (HL2) a UE5 Niagara (`make_soft_smoke` v `particle_presets.cpp`):
  - sdílený flipbook `smoke_soft_life_v2.png` 4×4 (1024 px) přehrávaný jednou přes život částice, neutrální barva obarvená barvou částice,
  - osvětlení scénou per-vertex (levné), takže kouř v tmavém levelu nesvítí; kdo chce svítící kouř, přepne v modulu Render stínování na Unshaded,
  - různé velikosti (Scale min/max široko), náhodná rotace s pomalým otáčením, náhodná délka života (±30 %), start menší a růst (Scale over Life),
  - u výbuchu: postupné vypouštění (Burst 0,55), rozlet do stran se silným odporem jen na začátku života (**křivka Damping**), potom vztlak. Pozor: v Godotu odpor brzdí i gravitaci/vztlak, takže kouř s odporem větším než vztlak nikdy nestoupne; proto křivka odporu, která po 30 % života klesne na nulu.
  - méně a větších částic, protože hlavní cenou kouře je překreslování průhledných ploch (overdraw).
- **Decals** (Bullet Hole, Scorch / Burn Mark, Glass Crack, Splatter) jsou neemisivní textury s barvou a alfou pro uzly `Decal`; mimo stopu je alfa 0.
  - **Bullet Hole** používá pro každý povrch vlastní tvar poškození. Barevná mapa a reliéf vycházejí ze stejných vzorků. Normála se počítá Sobelovým filtrem nad sousedními řádky výškového pole. Původní čísla povrchů 0, 1 a 2 zůstala přiřazena betonu, kovu a dřevu.
  - *Scorch / Burn Mark*: tmavé saze přecházející do spáleného okraje, roztřepený obrys, radiální pruhy výbuchu a ohořelý kruh. **Blast streaks = 0** dá spáleninu po ohni bez pruhů.
  - *Glass Crack*: pavučina radiálních a kruhových prasklin, rozdrcená matná zóna a průhledná díra.
  - *Splatter*: krev, olej nebo barva; roztřepená skvrna, kapky a protažené kapky ve směru +X (otoč přes Rotation).
- Kód je napsán nově. Neobsahuje ani nepřekládá shadery EffectTextureMakeru ani shadery ze Shadertoy; EffectTextureMaker slouží pouze jako vizuální reference.

### Ovládání

- **Levý panel** obsahuje galerii typů s náhledy, seskupenou do kategorií Fire & Explosions, Smoke & Clouds, Energy & Light, Shapes, Noise & Patterns a Decals.
- **Střed** ukazuje čtvercový náhled s volbou pozadí (Checker, Black, Dark, Gray, White), přepínač **Show Sheet** pro celý sprite sheet a transport (Play/Pause, časová osa, čas a číslo snímku). Při přehrávání a tažení posuvníků se náhled počítá v rychlé draft kvalitě; po pozastavení se překreslí v plné kvalitě.
- **Pravý inspektor** má sbalovací sekce:
  - *Effect* — parametry specifické pro vybraný typ (např. u exploze Radius, Billows, Billow size, Detail, Fire, Smoke, Density, Light angle, Life cycle), Seed s tlačítkem Random a Reset to Defaults.
  - *Color & Tone* — dvě barvy s popisky podle typu (např. Flame color / Hot color, Shadow color / Lit color), Exposure a Opacity.
  - *Motion & Mapping* — Speed, Rotation, Polar Coordinates a Seamless Tiling (jen pro vzory).
  - *Output* — Maps, Glow threshold, Emission energy, Resolution do 2048 px, Layout (samostatná textura, sheet 4×4, 8×8 nebo vlastní mřížka pro Water Splash), Frame rate a Duration.
  - *Post-processing* — Toon shading, prahování a rozmazání alfy, náhled alfa masky, Normal strength a color balance.
- **Spodní lišta** obsahuje vlevo Load Recipe a Save Recipe, uprostřed stav a vpravo Close, Export PNG a tlačítko pro přiřazení jedné, dvou nebo tří map. **Generate Decal Texture...** na kartě Decal otevře kategorii Decals. Přiřazení nastaví vybrané kanály přímo na uzlu Decal (`texture_albedo`, `texture_normal`, `texture_emission`).
- Recepty `.cfg` verze 3 ukládají typ, globální volby, postprocesy a parametry typu podle stabilních klíčů v sekci `[params]`. Recepty verze 1 a 2 se načtou se stejným typem, barvami, rychlostí a rotací; ostatní parametry dostanou výchozí hodnoty nového generátoru.

## Implementace

Workspace implementuje `FPSStudioParticleEditorPlugin` v `engine/editor/fps_studio/particle_editor_plugin.cpp`. Používá nativní uzly a resources Godotu, `EditorInspector`, vlastní náhledovou kopii a vestavěný VisualShader editor. Součástí zdokumentované designové reference je [particle_workspace_concept.png](images/particle_workspace_concept.png).

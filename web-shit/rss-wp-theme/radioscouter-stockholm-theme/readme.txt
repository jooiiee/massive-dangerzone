=== RadioScouter Stockholm ===
Bidragsgivare: Johan Mäki, RadioScouter i Stockholm
Webbplats: https://radioscouter.se
Version: 1.7.2
Kräver: WordPress 6.0, PHP 7.4
Licens: GPLv2 eller senare
Licens-URI: http://www.gnu.org/licenses/gpl-2.0.html

== BESKRIVNING ==
WordPress-tema för Föreningen RadioScouter i Stockholm - SCØUT, byggt enligt föreningens grafiska profil (v1.1, 2025-02-14).

Temat innehåller ingen fast text. Allt som visas redigeras i WordPress:
- Utseende → Anpassa → RadioScouter-temat: toppsektion, infokort, rubriker, knappar, kontaktuppgifter, sidfot, 404-sida, sök och övriga etiketter.
- Utseende → Anpassa → Webbplatsidentitet: logotyp, webbplatsens namn och slogan (namn och slogan används när rubrik/ingress i toppsektionen lämnas tomma).
- Utseende → Menyer: huvudmeny och sidfotsmeny.
- Sidor och inlägg: innehållet på startsidan och övriga sidor.

Fält som lämnas tomma döljs på webbplatsen.

PROFILFÄRGER:
- Profilfärg lila: #621388 (RGB 98, 19, 136 | CMYK 28, 86, 0, 47)
- Roströd: #882813 (RGB 136, 40, 19 | CMYK 0, 71, 86, 47)
- Scoutgrön: #398813 (RGB 57, 136, 19 | CMYK 58, 0, 86, 47)
- Petrolblå: #137388 (RGB 19, 115, 136 | CMYK 86, 15, 0, 47)

TYPOGRAFI:
- Grundtypsnitt: Roboto regular (400)
- Rubriker: Raleway extra bold (800)
- Kontrast, citat, undertitlar: Roboto Thin (100)
Typsnitten ligger i temat (assets/fonts/) – inga anrop till Google Fonts. Raleway heter "RSS Rubrik" i filerna eftersom licensen (SIL OFL) reserverar namnet Raleway för oförändrade filer. Licenser: assets/fonts/OFL.txt och assets/fonts/LICENSE-Apache-2.0.txt.

SIDHUVUD, SIDFOT OCH LOGOTYP:
Sidhuvudet och sidfoten är lila (profilfärgen) på alla sidor. På startsidan går sidhuvudet ihop med toppsektionen.
Logotypen laddas upp under Anpassa → Webbplatsidentitet → Logotyp. Använd den helt vita versionen (Grafisk profil/Logotyper/Logo Vit.png), eftersom profilen kräver vit logotyp på lila. Samma logotyp visas i sidhuvudet och sidfoten. Utan logotyp visas webbplatsens namn som text.
WordPress skapar en mindre kopia av logotypen vid uppladdning, så även stora PNG-filer laddas snabbt.

== KOMMA IGÅNG ==
1. Zippa mappen radioscouter-stockholm-theme och ladda upp den under Utseende → Teman → Lägg till nytt → Ladda upp tema. Aktivera temat.
2. Skapa en sida för startsidan och en för nyheter. Välj dem under Inställningar → Läsa ("En statisk sida").
3. Ladda upp logotypen under Utseende → Anpassa → Webbplatsidentitet och fyll i texterna under Utseende → Anpassa → RadioScouter-temat.
4. Skapa menyer under Utseende → Menyer och koppla dem till platserna Huvudmeny och Sidfotsmeny. Utan huvudmeny visas en lista över sidorna.

ENGELSK SIDA:
Under Anpassa → RadioScouter-temat → Sidhuvud väljer man "Engelsk sida" i en lista (där kan man också skapa en ny sida). Då visas en brittisk flagga i sidhuvudet, till höger om menyn på dator och till vänster om menyknappen på mobil. Flaggan länkar till sidan och sidans innehåll märks som engelska för skärmläsare. Texten som skärmläsare läser upp ("In English") ändras i fältet under. Utan vald sida visas ingen flagga.

MENYKNAPPAR:
En menypunkt med CSS-klassen "knapp" visas som en vit knapp i sidhuvudet (t.ex. "Bli medlem"). Fältet för CSS-klasser är dolt från början: öppna Skärmalternativ längst upp på sidan Utseende → Menyer och kryssa i "CSS-klasser". Skriv sedan knapp i fältet CSS-klasser på menypunkten.

SOCIALA MEDIER:
Under Anpassa → RadioScouter-temat → Kontakt & sidfot finns "Instagram: länk" och "Facebook: länk". Ifyllda länkar visas som vita ikoner under logotypen i sidfoten och öppnas i en ny flik. Ikonerna är WordPress egna (samma som i blocket Sociala ikoner). Tomma fält döljs.

SIDFOTENS TEXTRUTA:
Under Anpassa → RadioScouter-temat → Kontakt & sidfot finns "Text i sidfoten", en textredigerare med fetstil, kursiv, länkar, listor och rubriker. Texten visas i en egen kolumn i sidfoten.

STARTSIDAN:
Uppifrån och ned: toppsektion → infokort → innehållet på den statiska startsidan → de tre senaste inläggen.
Kontaktknappen bland infokorten länkar till det som står i "Kontaktknapp: länk" (en sida eller en e-postadress). Är fältet tomt används e-postadressen under Kontakt & sidfot.

KOMMENTARER:
Kommentarer är avstängda på hela webbplatsen. Inga kommentarer visas och inga nya kan skickas. Befintliga kommentarer ligger kvar i databasen.

KATEGORIFÄRGER:
Varje kategori får automatiskt en av profilfärgerna (standardkategorin blir lila).

== BILDER ==
Bilder och gallerier förstoras vid klick: bilden visas stort ovanpå sidan mot mörk bakgrund. I gallerier finns pilar för att bläddra. Stäng med ✕, Esc eller ett klick. Funktionen kan stängas av för en enskild bild i blockets inställningar ("Expandera vid klick"). Bilder som är länkade någon annanstans får ingen förstoring.

== KNAPPAR ==
Knappblocket har stilarna Lila, Scoutgrön, Petrolblå och Roströd (välj under Stilar i blockets inställningar).
Färdiga knappar finns som mönster: Mönster → RadioScouter → Knapp Lila, Knapp Röd, Knapp Grön och Knapp Blå. Texten är vit i rubriktypsnittet.

== ÄNDRINGAR ==
1.7.2
- Sidans bakgrund är helvit (#ffffff) så att bilder med vit bakgrund smälter in.

1.7.1
- Texten i blocket Media och text linjerar med sidans övriga text (ingen indragning).

1.7.0
- Brittisk flagga i sidhuvudet som länkar till en engelsk sida, vald i Anpassa.

1.6.0
- Länkar till Instagram och Facebook i sidfoten, som ikoner. Adresserna anges i Anpassa.

1.5.1
- Bilder och galleribilder förstoras vid klick (överlägg med mörk bakgrund och pilar i gallerier).

1.5.0
- Kontaktknappen bland infokorten har ett eget länkfält (sida eller e-postadress).
- Rubrik 2 finns i textredigeraren för sidfoten och ser ut som sidfotens övriga rubriker.
- Fyra knappmönster: Knapp Lila, Knapp Röd, Knapp Grön och Knapp Blå.
- Kommentarer avstängda på hela webbplatsen; kommentarsfälten i Anpassa borttagna.
- Startsidans eget innehåll visas före nyheterna, med samma vänsterkant.
- Mer luft mellan toppsektionens rubrik och knappar.

1.4.1
- Temats förhandsbild (screenshot.png) visar den helt vita logotypen på lila. Bilden används bara i listan under Utseende → Teman; byt den genom att ersätta filen och uppdatera temat.

1.4.0
- Sidhuvudet och sidfoten är alltid lila; inställningen "Sidhuvudets stil" är borttagen.
- En logotyp via WordPress Webbplatsidentitet i stället för fyra uppladdningsfält.
- Mobilmenyn är en hamburgerknapp utan text.
- Menypunkter med CSS-klassen "knapp" visas som knappar; fälten för menyknappen är borttagna.
- Ny formaterad textruta i sidfoten. Infokorten visas inte längre i sidfoten.
- Borttaget: anropssignal, webbplatsfältet i sidfoten, repeater-rutan och shortcoden [radioscouter_repeater].
- Hopplänken heter nu "Skärmläsarlänk: hoppa till innehållet" i Anpassa och har en förklaring.

1.3.0
- Logotyperna laddas upp i Anpassa i stället för att ligga i temat (de AI-ritade SVG-filerna är borttagna).
- Typsnitten ligger i temat i stället för att hämtas från Google Fonts.

1.2.0
- Alla texter flyttade till Anpassa; påhittade frekvenser och uppgifter borttagna.
- Mobilmeny, sidor för arkiv, sök, 404 och kommentarer.
- Inline-stilar och Tailwind-klasser ersatta med style.css.
- Sidhuvudets stil styr logotypversionen enligt grafiska profilen.
- SVG-uppladdning borttagen (säkerhetsrisk utan sanering).

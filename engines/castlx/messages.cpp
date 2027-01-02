/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "castlx/castlx.h"

namespace Castlx {

/**
 * @brief Texts and menu names of the messages, grouped by room
 */
void CastlxEngine::initMessages() {
	// Messages used in all rooms
	_txtNothingHappens.init(35, Common::String("L'utilisation de cet objet ne d\xE9""clenche rien de sp\xE9""cial."), Common::String("RIEN"));
	_txtTooManyObjects.init(42, Common::String("Vous ne pouvez pas r\xE9""cup\xE9""rer cet objet, $vous en transportez trop. $D\xE9""posez les objets superflus dans la poubelle de la cuisine."), Common::String("RIEN"));
	_txtCannotTake.init(50, Common::String("Impossible ou inutile de prendre cela."), Common::String(""));
	_txtNoEffect.init(35, Common::String("Votre action ne d\xE9""clenche rien."), Common::String(""));
	_txtCannotGo.init(30, Common::String("Impossible d'y aller."), Common::String(""));
	_txtNothingToSee.init(30, Common::String("Rien \xE0 voir de sp\xE9""cial."), Common::String(""));
	_txtSoundOff.init(60, Common::String("$ Musique et Sons DESACTIVES.$"), Common::String(" "));
	_txtSoundOn.init(60, Common::String("$  Musique et Sons  ACTIVES. $"), Common::String(" "));
	_txtOptions.init(60, Common::String("$ OPTIONS : Taper le num\xE9""ro correspondant $"), Common::String(" "));
	_txtOptionLoad.init(60, Common::String("$ Taper 1- CHARGEMENT DE LA DERNIERE PARTIE $"), Common::String(" "));
	_txtOptionSave.init(60, Common::String("$ Taper 2- SAUVEGARDE DE LA DERNIERE PARTIE $"), Common::String(" "));
	_txtOptionNewGame.init(60, Common::String("$ Taper 3- NOUVELLE PARTIE $"), Common::String(" "));
	_txtGameLoaded.init(60, Common::String("$ Derni\xE8""re partie lue, taper une touche.$"), Common::String(" "));
	_txtGameSaved.init(60, Common::String("$ Partie sauvegard\xE9""e, taper une touche.$"), Common::String(" "));

	// Room 00: age check
	_r00InfoAgeQuestion.init(28, Common::String("$  Avant de commencer vous $devez nous pr\xE9""ciser si vous$   avez plus de 18 ans ?$$    (O) Oui     (N) Non$"), Common::String(" "));
	_r00InfoTooYoung.init(40, Common::String("$ D\xE9""sol\xE9"" vous n'avez pas l'\xE2""ge requis $        pour jouer \xE0"" CASTL'X$"), Common::String(" "));

	// Room 01: gate
	_r01LookStatue.init(30, Common::String("Il s'agit d'un bronze massif."), Common::String("STATUE"));
	_r01LookBust.init(30, Common::String("On dirait que les pointes sont moins oxyd\xE9""es que le reste de la statue."), Common::String("POITRINE"));
	_r01UseNipple.init(0, Common::String(""), Common::String("TETON"));
	_r01LookGate.init(30, Common::String("Il fait bien trop noir pour s'aventurer dans l'all\xE9""e. N'oubliez pas que le panneau sur la grille mentionnait 'ATTENTION AUX PIEGES'."), Common::String("PORTE"));
	_r01ExitGate.init(0, Common::String(""), Common::String("PORTE"));
	_r01LookHouse.init(30, Common::String("A priori, cette demeure semble d\xE9""serte."), Common::String("MAISON"));
	_r01LookAlley.init(20, Common::String("Une all\xE9""e bien trac\xE9""e et remplie de gravillons."), Common::String("ALLEE"));
	_r01LookLawn.init(30, Common::String("Le gazon ne semble pas avoir \xE9""t\xE9"" tondu r\xE9""cemment."), Common::String("PELOUSE"));
	_r01LookShrub.init(30, Common::String("Cet arbuste porte des fruits ou des graines. Difficile de d\xE9""terminer son esp\xEA""ce."), Common::String("ARBUSTE"));
	_r01TakeSeeds.init(35, Common::String("Ok, vous venez de ramasser... $quelques graines."), Common::String("GRAINE"));
	_r01TakeGravel.init(35, Common::String("Ok, vous venez de ramasser... $une poign\xE9""e de gravillons."), Common::String("GRAVILLONS"));
	_r01LookOutbuildings.init(30, Common::String("Les d\xE9pendances ne sont pas accessibles depuis ce c\xF4""t\xE9""-ci de la maison."), Common::String("BARAQUEMENT"));

	// Room 02: hall
	_r02InfoWakeUp.init(50, Common::String("Vous finissez par reprendre connaissance..."), Common::String("HALL"));
	_r02InfoEnterHall.init(50, Common::String("Vous p\xE9n\xE9trez dans un vaste hall $o\xF9 le marbre le dispute aux dorures."), Common::String("ENTREE HALL"));
	_r02InfoMoanings.init(45, Common::String("Il vous semble entendre $des g\xE9missements venant du sol."), Common::String("CAVE"));
	_r02InfoGhost.init(25, Common::String("On dirait bien que quelqu'un appelle. Le son semble provenir du sous-sol."), Common::String("FANTOME"));
	_r02InfoLamentations.init(40, Common::String("Les lamentations s'amplifient quand vous vous \xE9loignez du hall.$Cela devient insupportable, $vos tympans vont \xE9""clater.$$Vous sombrez dans l'inconscience."), Common::String(""));
	_r02UseSwitch.init(35, Common::String("Vous venez d'allumer la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_r02UseSwitch_2.init(35, Common::String("Vous venez d'\xE9teindre la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_r02LookSwitch.init(50, Common::String("Il doit commander l'\xE9""clairage de la pi\xE8""ce"), Common::String("INTERRUPTEUR"));
	_r02LookArmchair.init(25, Common::String("Il s'agit d'un v\xE9ritable fauteuil Louis XVI"), Common::String("FAUTEUIL"));
	_r02TakeArmchair.init(25, Common::String("Vous ne pourrez pas l'emmener bien loin et de plus, il a une r\xE9""elle valeur. Fa\xEEtes y donc attention."), Common::String("FAUTEUIL"));
	_r02UseOnScaffold.init(40, Common::String("Voil\xE0 un meilleur emplacement $pour ce fauteuil."), Common::String("ECHAFFAUDAGE"));
	_r02LookStairs.init(50, Common::String("L'escalier-double m\xE8ne \xE0 l'\xE9tage sup\xE9rieur $o\xF9 se trouvent bureau et chambres."), Common::String("ESCALIER"));
	_r02ExitStairs.init(30, Common::String("Indiquez la pi\xE8""ce o\xF9 $vous d\xE9sirez vous rendre."), Common::String("ESCALIER"));
	_r02LookKitchen.init(25, Common::String("Cette porte donne acc\xE8s aux cuisines."), Common::String("CUISINE"));
	_r02ExitKitchen.init(0, Common::String(""), Common::String("CUISINE"));
	_r02ExitOutside.init(0, Common::String(""), Common::String("SORTIE"));
	_r02ExitDiningRoom.init(0, Common::String(""), Common::String("SALLE A MANGER"));
	_r02LookPainting.init(25, Common::String("Il s'agit d'un tableau repr\xE9sentant un jeune \xE9ph\xE8""be dans une posture tr\xE8s onirique."), Common::String("PEINTURE"));
	_r02LookPainting_2.init(45, Common::String("L'esquisse permet d'appr\xE9""cier $le corps parfait d'un jeune mod\xE8le."), Common::String("PEINTURE"));
	_r02LookPainting_3.init(25, Common::String("En d\xE9pit de l'\xE9""clairage insuffisant, il s'agit de toute \xE9vidence d'un croquis \xE9rotique."), Common::String("PEINTURE"));
	_r02LookMessage.init(45, Common::String("Il semble qu'un morceau de papier $soit coinc\xE9 entre le cadre et la toile."), Common::String("MESSAGE"));
	_r02TakeMessage.init(25, Common::String("Il est un peu haut pour que vous puissiez l'atteindre."), Common::String("MESSAGE"));
	_r02TakeMessage_2.init(30, Common::String("Vous escaladez pr\xE9""cautionneusement le fauteuil et r\xE9ussissez \xE0 attraper le message."), Common::String("MESSAGE"));
	_r02LookMaevaPortrait.init(25, Common::String("La tenue l\xE9g\xE8re du mod\xE8le d\xE9note avec son port aristocratique."), Common::String("TABLEAU DE MAEVA"));
	_r02LookBasin.init(30, Common::String("La vasque contient une cl\xE9."), Common::String("VASQUE"));
	_r02TakeBasin.init(37, Common::String("Vous laissez la vasque mais r\xE9""cup\xE9rez la cl\xE9 qu'elle contenait."), Common::String("VASQUE"));
	_r02TakeMaevaPortrait.init(50, Common::String("A moins d'en avoir une utilisation pr\xE9""cise, $pourquoi modifier l'agencement de ce hall?"), Common::String("TABLEAU DE MAEVA"));
	_r02TakePainting.init(25, Common::String("Ce tableau est trop bien fix\xE9 au mur."), Common::String("PEINTURE"));
	_r02LookLibraryDoor.init(40, Common::String("La porte de la biblioth\xE8que $est ferm\xE9""e \xE0 clef."), Common::String("PORTE BIBLIOTHEQUE"));
	_r02ExitLibraryDoor.init(0, Common::String(""), Common::String("PORTE BIBLIOTHEQUE"));
	_r02UseOnLibraryDoor.init(25, Common::String("La serrure est ouverte."), Common::String("PORTE BIBLIOTHEQUE"));
	_r02UseOnDoor.init(25, Common::String("La cl\xE9 ne convient pas \xE0 cette serrure."), Common::String("PORTE"));
	_r02LookMaevaRoomDoor.init(25, Common::String("La chambre de Ma\xEBva se trouve derri\xE8re."), Common::String("PORTE CHAMBRE DE MAEVA"));
	_r02ExitMaevaRoomDoor.init(0, Common::String(""), Common::String("PORTE CHAMBRE DE MAEVA"));
	_r02LookBedroomDoor.init(40, Common::String("Les chambres d'amis sont \xE0 l'\xE9tage."), Common::String("PORTE CHAMBRE"));
	_r02ExitBedroomDoor.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_r02ExitBedroomDoor_2.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_r02LookBathroomDoor.init(35, Common::String("Malheureusement, cette porte semble ferm\xE9""e \xE0 clef."), Common::String("PORTE SALLE DE BAINS"));
	_r02LookBathroomDoor_2.init(25, Common::String("La porte est ouverte."), Common::String("PORTE SALLE DE BAINS"));
	_r02ExitBathroomDoor.init(0, Common::String(""), Common::String("PORTE SALLE DE BAINS"));
	_r02UseOnBathroomDoor.init(35, Common::String("Comme dans les films de James Bond, vous crochetez la serrure.$A votre grande satisfaction, votre tentative est couronn\xE9""e de succ\xE8s."), Common::String("PORTE SALLE DE BAINS"));
	_r02LookChandelier.init(25, Common::String("Il s'agit d'une pi\xE8""ce de grande valeur qui doit faire son poids."), Common::String("LUSTRE"));
	_r02LookChandelier_2.init(25, Common::String("D\xE9""cidement, ce lustre vous \xE9merveille."), Common::String("LUSTRE"));
	_r02LookChandelier_3.init(35, Common::String("Mais votre satisfaction contemplative se transforme en terreur quand ses fixations c\xE8""dent et qu'il s'\xE9""crase sur vous. $Dans un fracas de verre bris\xE9 vous comprenez que la mal\xE9""diction de Castl'X \xE0 encore frapp\xE9."), Common::String("LUSTRE"));
	_r02TakeChandelier.init(25, Common::String("Allons, il est bien mieux o\xF9 il est."), Common::String("LUSTRE"));
	_r02LookWall.init(30, Common::String("Vous notez qu'un pan de mur peut pivoter."), Common::String("PAROI"));
	_r02UseWall.init(30, Common::String("Voil\xE0 une cache habilement camoufl\xE9""e. Elle est ind\xE9tectable si on ne connait pas son existence."), Common::String("PAROI"));
	_r02LookUrn.init(38, Common::String("Elle contient les cendres de Ma\xEBva. $Cela confirme vos pires craintes; $elle a quitt\xE9 notre monde. $Mais peut-\xEAtre qu'en levant $la mal\xE9""diction, pourra-t'elle $revenir parmi les vivants!"), Common::String("URNE"));
	_r02LookRecess.init(45, Common::String("Elle contient une urne fun\xE9raire."), Common::String("CACHE"));
	_r02UseOnUrn.init(41, Common::String("La potion n\xE9""cessite un ingr\xE9""dient qu'il vous manque. R\xE9""f\xE9rez-vous au livre de recettes ou au message en trois parties."), Common::String("URNE"));
	_r02UseOnUrn_2.init(0, Common::String(""), Common::String("URNE"));
	_r02InfoPotion.init(40, Common::String("Vous avez suivi la recette et rajout\xE9 un verre de liqueur du plaisir. $Vous avalez la mixture d'un trait. $Aussit\xF4t, vos sens de la perception $s'en trouvent alt\xE9r\xE9s."), Common::String("URNE"));
	_r02UseOnUrn_3.init(0, Common::String(""), Common::String("URNE"));
	_r02InfoNoExit.init(40, Common::String("L'incantation ne peut se faire $qu'en pr\xE9sence de l'urne."), Common::String(" "));
	_r02InfoSpiritJourney.init(40, Common::String("Votre esprit traverse les plans $et contacte celui de la malheureuse."), Common::String(" "));
	_r02InfoMaevaHorrified.init(40, Common::String("Mais vous voyez l'expression horrifi\xE9""e de Ma\xEBva qui semble fixer un lieu derri\xE8re vous. Vous fa\xEEtes demi-tour et votre sang se glace: votre corps est en train de dispara\xEEtre. Dans votre pr\xE9""cipitation vous n'avez pas du respecter toutes les conditions de l'incantation. Il doit vous manquer un objet familier appartenant \xE0 Ma\xEBva. Il est trop tard, vous voici \xE0 votre tour banni dans les limbes pour l'\xE9ternit\xE9. Vous avez bien rejoint Ma\xEBva mais s\xFBrement pas de la fa\xE7on dont vous l'escomptiez. Castl'X vient de faire une deuxi\xE8me victime."), Common::String(" "));
	_r02InfoDissociation.init(31, Common::String("Vous vous dissociez; vous voyez votre corps aller chercher l'urne et vous la rapporter! Est-ce bien-vous? Vous tenez en m\xEAme temps l'objet ayant appartenu \xE0 la d\xE9""funte. Vous \xEAtes \xE0 deux endroits simultan\xE9ment: $\xE0 Castl'X et dans l'Ether. L'effet de la potion se dissipe et bient\xF4t vous retrouverez votre \xE9tat normal. Vous criez pour enjoindre Ma\xEBva de vous accompagner.             Aucune r\xE9ponse. $  Des vertiges vous prennent. $           'MAEVA!'"), Common::String(" "));
	_r02InfoAwakening.init(40, Common::String("Vous \xE9mergez de l'inconscience.$ Un visage se penche sur vous."), Common::String(" "));
	_r02InfoCongratulations.init(30, Common::String("Bravo, tu as r\xE9ussi \xE0 vaincre la mal\xE9""diction de Castl'X.        Nous voici r\xE9unis ..."), Common::String(" "));
	_r02InfoCopyright.init(30, Common::String("$      (c) MEDIAGOGO 1996      "), Common::String(" "));

	// Room 03: kitchen
	_r03InfoSmell.init(50, Common::String("La cuisine semble d'une propret\xE9 parfaite. $Une l\xE9g\xE8re odeur de gaz vous chatouille le nez."), Common::String("CUISINE"));
	_r03LookHatch.init(30, Common::String("A tout coup, cette trappe permet d'acc\xE9""der \xE0 la cave."), Common::String("TRAPPE"));
	_r03ExitHatch.init(40, Common::String("Essayez plut\xF4t de la soulever."), Common::String("TRAPPE"));
	_r03UseHatch.init(35, Common::String("Effectivement un escalier tr\xE8s raide s'enfonce dans le sol."), Common::String("TRAPPE"));
	_r03LookSink.init(40, Common::String("Parfaitement propre et en \xE9tat."), Common::String("EVIER"));
	_r03LookStove.init(30, Common::String("Apr\xE8s manipulation des boutons, il semble qu'elle soit utilisable."), Common::String("GAZINIERE"));
	_r03UseOnStove.init(30, Common::String("Au moment o\xF9 vous grattez l'allumette vous r\xE9""alisez votre erreur: l'air \xE9tait impr\xE9gn\xE9 de gaz. Dommage ... l'explosion suit de quelques instants vos derni\xE8res pens\xE9""es."), Common::String("GAZINIERE"));
	_r03UseOnStove_2.init(30, Common::String("Vous v\xE9rifiez le bon fonctionnement de l'appareil et vous vous f\xE9licitez r\xE9troactivement d'avoir ouvert la fen\xEAtre. Gaz et \xE9tincelle n'ont jamais fait bon m\xE9nage."), Common::String("GAZINIERE"));
	_r03LookWindow.init(30, Common::String("Elle est \xE0 double vitrage; cela vaut mieux car la saison commence \xE0 fraichir."), Common::String("FENETRE"));
	_r03UseWindow.init(30, Common::String("Ce n'est point une mauvaise id\xE9""e \xE9tant donn\xE9 la concentration \xE9lev\xE9""e de gaz."), Common::String("FENETRE"));
	_r03LookHood.init(30, Common::String("Elle peut fonctionner en mode aspiration ou soufflerie."), Common::String("HOTTE"));
	_r03UseHood.init(30, Common::String("$L'appareil se met en marche.$"), Common::String("HOTTE"));
	_r03InfoBut.init(30, Common::String("$Mais, ...$"), Common::String(" "));
	_r03InfoObjectOnGrid.init(30, Common::String("$...mais il semble qu'un objet soit tomb\xE9 sur la grille de protection.$"), Common::String(" "));
	_r03LookObject.init(25, Common::String("Il s'agit d'un papier gras sur lequel on distingue des signes."), Common::String("OBJET"));
	_r03TakeObject.init(35, Common::String("Les mailles de la grille $sont trop fines."), Common::String("OBJET"));
	_r03LookGrid.init(50, Common::String("Elle est fix\xE9""e par quelques vis. $Il ne devrait pas \xEAtre trop dur de la d\xE9monter."), Common::String("GRILLE"));
	_r03LookPlant.init(40, Common::String("Voil\xE0 une esp\xE8""ce exotique qui aurait $bien besoin d'\xEAtre arros\xE9""e."), Common::String("PLANTE"));
	_r03LookPot.init(30, Common::String("Rien de sp\xE9""cial n'est dissimul\xE9 \xE0 l'int\xE9rieur."), Common::String("MARMITE"));
	_r03TakePot.init(40, Common::String("Vous venez de prendre une marmite."), Common::String("MARMITE"));
	_r03LookPans.init(40, Common::String("Il s'agit d'ustensiles en cuivre."), Common::String("CASSEROLES"));
	_r03LookDrawer.init(30, Common::String("Il ne contient que des couverts sans int\xE9r\xEAt particulier."), Common::String("TIROIR"));
	_r03LookDrawer_2.init(30, Common::String("S'y trouvent un tire-bouchon et un livret de cuisine."), Common::String("TIROIR"));
	_r03UseDrawer.init(0, Common::String(""), Common::String("TIROIR"));
	_r03LookBook.init(25, Common::String("Il s'agit d'un recueil culinaire de recettes orientales. Certaines pages sont manquantes."), Common::String("LIVRE"));
	_r03TakeBook.init(30, Common::String("Ok, vous venez de prendre un livre de recettes."), Common::String("LIVRE"));
	_r03LookCorkscrew.init(30, Common::String("Il s'agit d'un tire-bouchon."), Common::String("TIRE-BOUCHON"));
	_r03TakeCorkscrew.init(30, Common::String("Ok, vous venez de prendre un tire-bouchon."), Common::String("TIRE-BOUCHON"));
	_r03UseOnGrid.init(30, Common::String("Apr\xE8s avoir retir\xE9 la grille, vous r\xE9""cup\xE9rez l'objet qui s'av\xE8re \xEAtre une page tr\xE8s endommag\xE9""e d'un livre de recettes."), Common::String(""));
	_r03UseOnPans.init(30, Common::String("Vous avez r\xE9uni tous les ingr\xE9""dients sauf le Gingembre."), Common::String("CASSEROLES"));
	_r03UseOnPans_2.init(30, Common::String("Et voil\xE0 pour mettre la derni\xE8re touche \xE0 cette excellente recette."), Common::String("CASSEROLES"));
	_r03LookPans_2.init(30, Common::String("Cette casserole contient d\xE9sormais une excellente recette aphrodisiaque."), Common::String("CASSEROLES"));
	_r03ExitCellar.init(0, Common::String(""), Common::String("CAVE"));
	_r03ExitHall.init(0, Common::String(""), Common::String("HALL"));
	_r03InfoTrashBinEmpty.init(30, Common::String("La poubelle est vide."), Common::String("POUBELLE"));
	_r03UseOnTrashBin.init(50, Common::String("Vous venez de d\xE9posez cet objet dans la poubelle."), Common::String("POUBELLE"));
	_r03UseOnTrashBin_2.init(50, Common::String("La poubelle est pleine."), Common::String("POUBELLE"));
	_r03LookTrashBin.init(0, Common::String(""), Common::String("POUBELLE"));

	// Room 04: cellar
	_r04InfoDark.init(40, Common::String("La cave ne semble pas du tout \xE9""clair\xE9""e."), Common::String("CAVE"));
	_r04InfoGhost.init(38, Common::String("Visiteur, tu es s\xFBrement celui que j'attendais. Non, ne fuis pas. Mon aspect fant\xF4matique ne doit pas t'effrayer. Je dois mon triste sort \xE0 une mal\xE9""diction que recelle cette demeure. Il faut que tu m'aides \xE0 recouvrer mon \xE9tat terrestre et mon enveloppe charnelle."), Common::String("CAVE"));
	_r04InfoGhost_2.init(27, Common::String("Le temps presse et bient\xF4t je me dissolverais dans les limbes \xE0 tout jamais. Il existe une incantation susceptible de me rendre mon \xE9tat originel. Mais je n'en sais pas plus. Je ne croyais pas \xE0 cette mal\xE9""diction. Tu dois trouver tous les \xE9l\xE9ments dans le ch\xE2teau mais o\xF9 exactement, je ne puis te le dire. La biblioth\xE8que semble l'endroit le plus indiqu\xE9 mais je peux \xEAtre dans l'erreur. "), Common::String("CAVE"));
	_r04InfoGhost_3.init(24, Common::String("Je t'en prie, aide-moi. Je saurais te remercier. Mon \xE9nergie baisse, il me faut partir ou risquer de pr\xE9""cipiter ma destruction. Mon attachement \xE0 cette demeure est tel que je pourrais t'appara\xEEtre si ta progression m'en donne l'occasion et l'\xE9nergie. Je compte sur toi, ne m'abandonne pas."), Common::String("CAVE"));
	_r04LookGhostAura.init(0, Common::String(""), Common::String("AURA FANTOMATIQUE"));
	_r04LookLadder.init(30, Common::String("Il s'agit d'une \xE9""chelle $qui a l'air robuste."), Common::String("ECHELLE"));
	_r04TakeLadder.init(30, Common::String("A s'aventurer dans une pi\xE8""ce sombre, on risque la ch\xFBte."), Common::String("ECHELLE"));
	_r04LookBottle.init(30, Common::String("A s'aventurer dans une pi\xE8""ce sombre, on risque la ch\xFBte."), Common::String("BOUTEILLE"));
	_r04LookPillar.init(50, Common::String("Le plafond vo\xFBt\xE9 repose sur $ces piliers qui font bien 5m de haut."), Common::String("PILIER"));
	_r04LookPillar_2.init(35, Common::String("Un boitier m\xE9tallique avec un symbole \xE9lectrique y est fix\xE9."), Common::String("PILIER"));
	_r04LookElectricBox.init(30, Common::String("Cela ressemble \xE0 un boitier prot\xE9geant des \xE9l\xE9ments \xE9lectriques sensibles."), Common::String("BOITIER"));
	_r04UseElectricBox.init(45, Common::String("Vous venez d'actionner la manette."), Common::String("BOITIER"));
	_r04LookPillar_3.init(35, Common::String("Il y a aussi un disjoncteur dispos\xE9 sur ce pilier. $Il est mentionn\xE9: $'Interrupteur \xE9""clairage grenier et alimentation salon'."), Common::String("PILIER"));
	_r04UseLever.init(35, Common::String("Le disjoncteur du grenier et du salon est d\xE9sormais activ\xE9."), Common::String("MANETTE"));
	_r04UseLever_2.init(35, Common::String("Vous venez de couper le courant pour le grenier et le salon."), Common::String("MANETTE"));
	_r04LookBottles.init(24, Common::String("Il s'agit de grand-crus$   comme celui-ci."), Common::String("BOUTEILLES"));
	_r04LookBottles_2.init(30, Common::String("A nouveau de grand-crus \xE0 l'exception d'une bouteille tr\xE8s sale. Son \xE9tat ext\xE9rieur laisse pr\xE9sumer un \xE2ge v\xE9n\xE9rable. Vous devriez peut-\xEAtre l'essuyer avant de la prendre."), Common::String("BOUTEILLES"));
	_r04LookBottles_3.init(30, Common::String("Il s'agit \xE0 nouveau de grand-crus."), Common::String("BOUTEILLES"));
	_r04TakeBottle.init(30, Common::String("Mieux vaudrait s'abstenir \xE0 moins que vous ne teniez \xE0 salir vos poches."), Common::String("BOUTEILLE"));
	_r04UseOnBottle.init(45, Common::String("Vous essuyez d\xE9licatement cette bouteille. On dirait bien qu'un papier est roul\xE9 \xE0 l'int\xE9rieur. De quoi peut-il s'agir ?"), Common::String("BOUTEILLE"));
	_r04TakeBottle_2.init(45, Common::String("Le contenu de la bouteille semblant tr\xE8s fragile, mieux vaudrait l'ouvrir sur place plut\xF4t que de l'emmener avec vous."), Common::String("BOUTEILLE"));
	_r04LookBottle_2.init(28, Common::String("On dirait bien qu'un papier est roul\xE9 \xE0 l'int\xE9rieur."), Common::String("BOUTEILLE"));
	_r04InfoPhotoCrumbles.init(30, Common::String("Suite \xE0 votre examen le clich\xE9 tombe en morceaux."), Common::String("BOUTEILLE"));
	_r04UseOnBottle_2.init(35, Common::String("Le document roul\xE9 \xE0 l'int\xE9rieur s'av\xE8re \xEAtre une photographie."), Common::String("BOUTEILLE"));
	_r04LookBottles_4.init(30, Common::String("De prime abord, il s'agit de mousseux mais vous n'arrivez pas \xE0 les atteindre."), Common::String("BOUTEILLES"));
	_r04UseOnBottles.init(30, Common::String("Vous pouvez enfin acc\xE9""der \xE0 ces bouteilles."), Common::String("BOUTEILLES"));
	_r04LookBottles_5.init(30, Common::String("Il s'agit effectivement de Champagnes mill\xE9sim\xE9s."), Common::String("BOUTEILLES"));
	_r04LookBottles_6.init(30, Common::String("Tiens, celles-ci ne portent qu'une \xE9tiquette manuscrite : Liqueur de plaisir."), Common::String("BOUTEILLES"));
	_r04TakeBottle_3.init(30, Common::String("Vous venez de prendre une liqueur de plaisir."), Common::String("BOUTEILLE"));
	_r04LookRoom.init(30, Common::String("Le cellier se prolonge par d'autres pi\xE8""ces identiques. Des bouteilles y sont stock\xE9""es. Ce sont essentiellement de grand-crus plus r\xE9""cents. Mieux vaut les laisser se bonifier."), Common::String("SALLE"));
	_r04ExitRoom.init(30, Common::String("Inutile de s'y aventurer, d'ailleurs il y fait trop sombre."), Common::String("SALLE"));
	_r04TakeLadder_2.init(30, Common::String("Si vous avez besoin d'une \xE9""chelle, vous saurez o\xF9 en trouver une; il suffira de cliquer sur l'ic\xF4ne Echelle de votre inventaire pour l'utiliser."), Common::String("ECHELLE"));
	_r04LookFloor.init(30, Common::String("Il semble tr\xE8s poussi\xE9reux \xE0 cet emplacement. $Cependant, un texte semble grav\xE9 sur les dalles."), Common::String("SOL"));
	_r04UseOnFloor.init(35, Common::String("Vous d\xE9poussi\xE9rez le sol. $Le message devient plus net."), Common::String("SOL"));
	_r04UseOnFloor_2.init(53, Common::String("$    Ca y est vous avez la traduction du texte :$$Que ceux qui par le stupre et la luxure ont v\xE9""cu et souill\xE9 cette maison, soient exil\xE9s dans l'ether.$$Et que le feu d\xE9moniaque qui les habite consume leurs corps et les d\xE9livre du p\xE8""ch\xE9.$"), Common::String("SOL"));
	_r04LookFloor_2.init(50, Common::String("L'inscription grav\xE9""e sur le sol est en latin et vos connaissances linguistiques ont un peu perdu depuis le lyc\xE9""e."), Common::String("SOL"));
	_r04LookFloor_3.init(30, Common::String("Ca y est vous avez la traduction du texte.$Que ceux qui par le stupre et la luxure ont v\xE9""cu et souill\xE9 cette maison, soient exil\xE9s dans l'ether Et que le feu d\xE9moniaque qui les habite consume leurs corps et les d\xE9livre du p\xE8""ch\xE9."), Common::String("SOL"));
	_r04LookCrate.init(30, Common::String("Elle contient divers ustensiles \xE9lectriques: cables, rallonges, $tournevis, piles,..."), Common::String("CAISSE"));
	_r04LookCrate_2.init(30, Common::String("Elle ne contient plus que divers ustensiles \xE9lectriques inutilisables ..."), Common::String("CAISSE"));
	_r04TakeTools.init(30, Common::String("Ok, vous avez d\xE9sormais des piles et un tournevis."), Common::String("USTENSILES"));
	_r04ExitKitchen.init(0, Common::String(""), Common::String("CUISINE"));

	// Room 05: dining room
	_r05InfoMaeva.init(30, Common::String("Bonjour, mon courageux chevalier. Je vois que tu progresses dans l'exploration de cette demeure et de ses secrets puisque tu as s\xFB m'y ramener... pour quelques trop courts instants. Surtout ne t'avise pas de go\xFBter au souper, des champignons v\xE9n\xE9neux se sont gliss\xE9s parmi ceux ayant servi \xE0 pr\xE9parer la soupe. Dans les semaines qui ont pr\xE9""c\xE9""d\xE9 mon d\xE9part, il y a eu de nombreux incidents de ce type: ch\xFBte de pots de fleurs, fils \xE9lectriques d\xE9nud\xE9s, ... Sans doute s'agit-il de co\xEFncidences mais j'en doute. C'est comme-ci des forces obscures avaient tent\xE9 de m'\xE9liminer par n'importe quel moyen . Je suppose qu'il faut y voir un autre aspect de la mal\xE9""diction. Prend garde \xE0 toi, il subsiste peut-\xEAtre d'autres pi\xE8ges qui m'\xE9taient destin\xE9s. Maintenant, je dois partir. A bient\xF4t."), Common::String(" "));
	_r05InfoMaeva_2.init(30, Common::String("Sa voix se fait lointaine et seul un murmure vous parvient ... biblioth\xE8que ... ouvrages ... minuit."), Common::String(" "));
	_r05LookTable.init(40, Common::String("Les couverts sont dispos\xE9s, et curieusement il n'y a aucune trace de poussi\xE8re. De plus, certaines assiettes contiennent encore de la soupe."), Common::String("TABLE"));
	_r05LookPlate.init(30, Common::String("Cette assiette est en porcelaine mais vide."), Common::String("ASSIETTE"));
	_r05LookPlate_2.init(30, Common::String("Cette assiette en porcelaine est \xE0 moiti\xE9 remplie par une soupe de champignons. L'odeur qui s'en d\xE9gage n'est pas tr\xE8s engageante."), Common::String("ASSIETTE"));
	_r05UseSoup.init(30, Common::String("$Tout compte fait, cette soupe \xE9tait loin d'\xEAtre l'insipide brouet que vous supposiez.$"), Common::String("SOUPE"));
	_r05InfoSoup.init(40, Common::String("$Mais! $Mais, votre estomac vous d\xE9mange. Cette sensation d\xE9sagr\xE9""able s'amplifie. $Cela devient insupportable.$"), Common::String("SOUPE"));
	_r05InfoSoup_2.init(40, Common::String("Vous \xEAtes pris de vomissements.$Vous vous rendez compte que le plat devait \xEAtre empoisonn\xE9 et qu'il s'agit de votre dernier repas.$Jamais vous ne verrez Ma\xEBva.$Castl'x a fait une nouvelle victime, telle est votre ultime pens\xE9""e."), Common::String("SOUPE"));
	_r05LookCutlery.init(30, Common::String("Ils sont en argent."), Common::String("COUVERTS"));
	_r05TakeCutlery.init(45, Common::String("Vous prenez quelques couverts en argent."), Common::String("COUVERTS"));
	_r05LookArmchair.init(30, Common::String("C'\xE9tait celui qu'occupait habituellement Ma\xEBva."), Common::String("FAUTEUIL"));
	_r05LookCup.init(40, Common::String("Cette coupe en cristal est vide."), Common::String("COUPE"));
	_r05LookCup_2.init(30, Common::String("Et dire que Ma\xEBva a pos\xE9 ses l\xE8vres sur cette coupe. D'ailleurs, vous sentez sa pr\xE9sence diffuse."), Common::String("COUPE"));
	_r05TakeCup.init(30, Common::String("Vous prenez sur vous cette coupe au cas o\xF9 Ma\xEBva aurait soif lors d'une prochaine apparition. Pourtant vous doutez qu'un fant\xF4me puisse \xEAtre sujet au manque de nourriture ou de boisson!"), Common::String("COUPE"));
	_r05LookCandelabra.init(30, Common::String("Les chandelles sont neuves."), Common::String("CHANDELIER"));
	_r05TakeCandelabra.init(30, Common::String("Vous risquez de l'ab\xEEmer.Par contre, en grattant un peu les bougies, vous vous apercevez qu'elles d\xE9gagent une senteur inhabituelle."), Common::String("CHANDELIER"));
	_r05LookCandelabra_2.init(30, Common::String("Attention \xE0 vous car les chandelles sont allum\xE9""es..."), Common::String("CHANDELIER"));
	_r05TakeCandelabra_2.init(30, Common::String("Maladroit que vous \xEAtes, vos habits prennent feu. $Jamais vous ne verrez Daphn\xE9. Castl'x a fait une nouvelle victime, telle est votre ultime pens\xE9""e."), Common::String("CHANDELIER"));
	_r05UseOnCandelabra.init(30, Common::String("Une douce senteur envahit la pi\xE8""ce. Au bout de quelques instants, une \xE9trange torpeur s'empare de vous. Mieux vaudrait vous asseoir..."), Common::String("CHANDELIER"));
	_r05ExitLivingRoom.init(0, Common::String(""), Common::String("SALON"));
	_r05ExitHall.init(0, Common::String(""), Common::String("HALL"));
	_r05LookPainting.init(30, Common::String("Rien de sp\xE9""cial \xE0 voir $sur ce tableau."), Common::String("TABLEAU"));
	_r05LookPainting_2.init(30, Common::String("Il ne se d\xE9marque gu\xE8re des autres si ce n'est qu'il est l\xE9g\xE8rement inclin\xE9."), Common::String("TABLEAU"));
	_r05UsePainting.init(30, Common::String("En le manipulant pour le remettre d'aplomb, vous le soulevez et apercevez un coffre-fort mural."), Common::String("TABLEAU"));
	_r05LookSafe.init(30, Common::String("Il est ferm\xE9 et poss\xE8""de 7 molettes crant\xE9""es qui acceptent aussi bien des chiffres que des lettres. Vous n'osez imaginer le nombre de combinaisons possibles."), Common::String("COFFRE"));
	_r05UseSafe.init(30, Common::String("La chance \xE9tant avec vous en cette p\xE9riode (n'avez-vous pas gagn\xE9 10 F la semaine pass\xE9""e au loto!), vous essayez quelques combinaisons, sans r\xE9sultats."), Common::String("COFFRE"));
	_r05UseOnSafe.init(40, Common::String("Daphn\xE9""1, voil\xE0 qui fait sept lettres.$       Pourquoi ne pas essayer? $                 clic$                 clic$                 clic$                 clic$                 clic$                 clic$                 cloc$Bravo, c'\xE9tait la bonne combinaison. Voyons un peu ce que ce coffre a dans le ventre..."), Common::String("COFFRE"));
	_r05LookSafe_2.init(50, Common::String("Le coffre contient un morceau du message."), Common::String("COFFRE"));
	_r05UseSafe_2.init(30, Common::String("Vous r\xE9""cup\xE9rez un autre morceau du message."), Common::String("COFFRE"));
	_r05LookChandelier.init(25, Common::String("Il est de taille plus modeste compar\xE9 \xE0 celui du hall, mais tout aussi magnifique."), Common::String("LUSTRE"));
	_r05TakeChandelier.init(25, Common::String("Allons, il est bien mieux o\xF9 il est."), Common::String("LUSTRE"));
	_r05LookMirror.init(0, Common::String(""), Common::String("MIROIR"));

	// Room 06: living room
	_r06LookCushion.init(30, Common::String("Il est bien rembourr\xE9 et recouvert de satin."), Common::String("COUSSIN"));
	_r06LookClock.init(30, Common::String("Mod\xE8le classique avec un carillon 'Westminster'."), Common::String("HORLOGE"));
	_r06TakeClock.init(30, Common::String("Votre montre indique l'heure et est nettement moins encombrante! $(En plus elle semble scell\xE9""e sur la chemin\xE9""e.)"), Common::String("HORLOGE"));
	_r06LookTv.init(30, Common::String("Il s'agit d'un t\xE9l\xE9viseur haut de gamme."), Common::String("TELEVISEUR"));
	_r06LookVcr.init(30, Common::String("Il s'agit d'un magn\xE9toscope. Vous prenez la t\xE9l\xE9""commande qui \xE9tait pos\xE9""e dessus."), Common::String("MAGNETOSCOPE"));
	_r06LookVcr_2.init(30, Common::String("Il s'agit d'un magn\xE9toscope."), Common::String("MAGNETOSCOPE"));
	_r06UseOnVcr.init(30, Common::String("Vous allez assister \xE0 une s\xE9""ance priv\xE9""e. Vous devinez la signification du terme S\xE9""ance Priv\xE9""e."), Common::String("MAGNETOSCOPE TV"));
	_r06UseTv.init(30, Common::String("L'appareil ne se met pas en marche. C'est comme-ci il n'\xE9tait pas aliment\xE9, pourtant son cable est bien branch\xE9 \xE0 la prise murale."), Common::String("TV"));
	_r06UseTv_2.init(30, Common::String("Utilisez la t\xE9l\xE9""commande."), Common::String("TV"));
	_r06UseVcr.init(30, Common::String("Utilisez la t\xE9l\xE9""commande."), Common::String("MAGNETOSCOPE"));
	_r06UseVcr_2.init(30, Common::String("L'appareil ne se met pas en marche. C'est comme-ci il n'\xE9tait pas aliment\xE9, pourtant son cable est bien branch\xE9 \xE0 la prise murale."), Common::String("MAGNETOSCOPE"));
	_r06LookBook.init(50, Common::String("Curieux ouvrage, il s'agit en fait $d'un boitier en forme de livre."), Common::String("LIVRE"));
	_r06UseBook.init(30, Common::String("En l'ouvrant, vous notez son contenu: une cassette vid\xE9o que vous prenez avec vous."), Common::String("LIVRE"));
	_r06UseOnVcr_2.init(35, Common::String("Allumez d'abord l'appareil."), Common::String("MAGNETOSCOPE"));
	_r06UseOnVcr_3.init(22, Common::String("Vous venez d'allumer le magn\xE9toscope $et le t\xE9l\xE9viseur."), Common::String("MAGNETOSCOPE"));
	_r06LookPaintings.init(30, Common::String("La qualit\xE9 in\xE9gale des toiles vous laisse \xE0 penser que certaines doivent \xEAtre de p\xE2les reproductions."), Common::String("TABLEAU"));
	_r06LookPainting.init(30, Common::String("Il s'agit d'une excellente reproduction d'une toile \xE9rotique."), Common::String("TABLEAU"));
	_r06LookCandelabra.init(30, Common::String("Il est \xE0 4 branches et ne comporte aucune chandelle."), Common::String("CHANDELIER"));
	_r06TakeCandelabra.init(35, Common::String("Il risque d'ab\xEEmer vos poches."), Common::String("CHANDELIER"));
	_r06LookDuck.init(30, Common::String("Il s'agit d'une poterie."), Common::String("CANARD"));
	_r06UseOnDuck.init(30, Common::String("Il s'agit d'une poterie. $Vous remarquez que le cou est viss\xE9 sur le corps."), Common::String("CANARD"));
	_r06LookDuck_2.init(40, Common::String("Le cou parait viss\xE9 sur le corps."), Common::String("CANARD"));
	_r06TakeDuck.init(30, Common::String("Vous prenez avec pr\xE9""caution cette poterie en forme de canard."), Common::String("CANARD"));
	_r06UseDuck.init(30, Common::String("Effectivement, vous s\xE9parez la t\xEAte du reste du corps. Ce dernier est creux et contient un vibromasseur en or que vous r\xE9""cup\xE9rez. Ma\xEBva l'avait cach\xE9 ici en cas d'urgence."), Common::String("CANARD"));
	_r06LookHearth.init(30, Common::String("Etrange, le feu br\xFBle, pourtant la b\xFB""che aurait d\xFB \xEAtre consum\xE9""e depuis longtemps. Vous ne ressentez aucune sensation de chaleur ni de br\xFBlures."), Common::String("ATRE"));
	_r06LookHearth_2.init(30, Common::String("Vous apercevez une ouverture derri\xE8re l'\xE2tre, suffisamment large pour y p\xE9n\xE9trer."), Common::String("ATRE"));
	_r06ExitHearth.init(0, Common::String(""), Common::String("ATRE"));
	_r06LookBookcase.init(30, Common::String("La bibloth\xE8que contient de nombreux ouvrages historiques."), Common::String("BIBLIOTHEQUE"));
	_r06LookBathrobe.init(30, Common::String("Il s'agit d'un peignoir. En le soulevant vous apercevez un mouchoir."), Common::String("PEIGNOIR"));
	_r06LookHandkerchief.init(30, Common::String("Il est grav\xE9 \xE0 la lettre M."), Common::String("MOUCHOIR"));
	_r06TakeHandkerchief.init(50, Common::String("Ok, vous venez de prendre un mouchoir."), Common::String("MOUCHOIR"));
	_r06LookDictionaries.init(30, Common::String("Il s'agit de dictionnaires."), Common::String("LIVRES"));
	_r06TakeDictionaries.init(40, Common::String("Vous prenez ces ouvrages. $En les prenant, vous d\xE9""couvrez un objet qui \xE9tait dissimul\xE9 derri\xE8re.$Vous r\xE9""cup\xE9rez \xE9galement sur l'\xE9tag\xE8re 2 disquettes de jeu pour micro."), Common::String("LIVRES"));
	_r06LookBottle.init(30, Common::String("Il s'agit d'une bouteille dont le contenu est un bateau miniature."), Common::String("BOUTEILLE"));
	_r06TakeBottle.init(30, Common::String("Vous r\xE9""cup\xE9rez la bouteille et en la regardant de plus pr\xE8s vous d\xE9""chiffrez le nom de bapt\xE8me du bateau.$Il s'agit du DAPHNE 1."), Common::String("BOUTEILLE"));
	_r06LookPainting_2.init(50, Common::String("Ce tableau parait l\xE9g\xE8rement pench\xE9."), Common::String("TABLEAU"));
	_r06UsePainting.init(50, Common::String("Voil\xE0, vous l'avez remis d'aplomb."), Common::String("TABLEAU"));
	_r06UseClock.init(30, Common::String("L'heure est exacte et de plus, il faudrait pouvoir tourner les vis de r\xE9glages des aiguilles."), Common::String("HORLOGE"));
	_r06UseOnClock.init(30, Common::String("Vous ne r\xE9sistez pas au plaisir de faire d\xE9""crire un tour de cadran aux aiguilles. A un moment donn\xE9, un claquement se fait entendre et ..."), Common::String("HORLOGE"));
	_r06LookAshtray.init(50, Common::String("Il est en onyx et repose $sur des ouvrages \xE0 la reliure \xE9paisse."), Common::String("CENDRIER"));
	_r06TakeAshtray.init(30, Common::String("Ok, vous venez de prendre un cendrier. Il est vide."), Common::String("CENDRIER"));
	_r06LookVase.init(30, Common::String("Il semble que le vase $ne soit pas vide."), Common::String("VASE"));
	_r06TakeVase.init(34, Common::String("Ce vase est bien trop fragile pour le prendre, par contre vous r\xE9""cup\xE9rez une petite cl\xE9."), Common::String("VASE"));
	_r06LookVase_2.init(30, Common::String("Ce vase est d\xE9sormais vide."), Common::String("VASE"));
	_r06ExitDiningRoom.init(0, Common::String(""), Common::String("SALLE A MANGER"));
	_r06LookVase_3.init(50, Common::String("Ce vase contient des fleurs s\xE9""ch\xE9""es."), Common::String("VASE"));
	_r06LookHalogenLamp.init(30, Common::String("Cet halog\xE8ne ne marche pas. L'ampoule doit \xEAtre grill\xE9""e."), Common::String("HALOGENE"));
	_r06UseOnTv.init(30, Common::String("Le t\xE9l\xE9viseur est allum\xE9."), Common::String("TV"));
	_r06UseOnVcr_4.init(30, Common::String("Le magn\xE9toscope est allum\xE9."), Common::String("MAGNETOSCOPE"));

	// Room 07: dungeon
	_r07InfoRoom.init(30, Common::String("Vous \xEAtes partag\xE9 entre le sentiment d'entrer dans une salle de tortures ou dans l'annexe d'un sex-shop."), Common::String("PIECE"));
	_r07LookBrazier.init(30, Common::String("Des fers tr\xE8s rouill\xE9s sont encore pos\xE9s sur le brasero."), Common::String("BRASERO"));
	_r07LookTortureBench.init(30, Common::String("Au vu du mobilier, la table a du \xEAtre t\xE9moin de bien des jeux sp\xE9""ciaux."), Common::String("BANC DE TORTURE"));
	_r07LookChains.init(30, Common::String("La pi\xE8""ce doit \xEAtre un ancien cachot qui a \xE9t\xE9 reconvertie en salle de plaisirs."), Common::String("CHAINES"));
	_r07LookHooks.init(30, Common::String("Ils ont l'air \xE9mouss\xE9s."), Common::String("CROCHET"));
	_r07UseStrapOn.init(30, Common::String("Il fonctionne \xE0 piles. $Mais le logement pr\xE9vu \xE0 cet effet est vide."), Common::String("PROTHESE"));
	_r07UseOnStrapOn.init(35, Common::String("Vous ins\xE9rez les piles mais rien ne se passe. Quelque chose doit cl\xF4""cher. Les piles sont sans doute d\xE9""charg\xE9""es pourtant elles avaient l'air r\xE9""centes."), Common::String("PROTHESE"));
	_r07LookStrapOn.init(30, Common::String("Distrait que vous \xEAtes, vous aviez invers\xE9 le sens des piles. Le ronronnement indique que l'ustensile est en parfait \xE9tat de marche... Voil\xE0 qui aurait plu \xE0 la ch\xE2telaine..."), Common::String("PROTHESE"));
	_r07UseStrapOn_2.init(30, Common::String("Bravo, comment as-tu devin\xE9 que c'\xE9tait mon compagnon m\xE9""canique favori. Contrairement aux hommes, il ne m'a jamais d\xE9\xE7ue. Mais je sais que si nous nous rencontrons, tu ne me decevras pas... $Pour cela, il te faut encore assembler les autres morceaux de l'\xE9nigme."), Common::String("PROTHESE"));
	_r07TakeStrapOn.init(30, Common::String("Vous venez de prendre le compagnon m\xE9""canique favori $de la ch\xE2telaine."), Common::String("PROTHESE"));
	_r07LookVibrator.init(40, Common::String("Il s'agit d'un tr\xE8s long mod\xE8le."), Common::String("VIBRO"));
	_r07LookVibrator_2.init(40, Common::String("Il s'agit d'une proth\xE8se creuse."), Common::String("VIBRO"));
	_r07LookVibrator_3.init(30, Common::String("Ce mod\xE8le comprend un dispositif de gonflage. Dernier cri!"), Common::String("VIBRO"));
	_r07LookVibrator_4.init(30, Common::String("Il s'agit d'un mod\xE8le r\xE9""aliste \xE0 ventouse."), Common::String("VIBRO"));
	_r07LookGadget.init(30, Common::String("Vous imaginez ais\xE9ment l'utilisation de cet objet."), Common::String("GADGET"));
	_r07LookStrapOn_2.init(30, Common::String("Il s'agit d'une proth\xE8se avec harnais qui se fixe \xE0 la ceinture. Ma\xEBva et ses amies devaient parfois rester entre elles. Ce mod\xE8le dont elle raffolait dispose d'un compartiment \xE0 piles."), Common::String("PROTHESE"));
	_r07TakeStrapOn_2.init(30, Common::String("Vous avez le sentiment que cet objet est vital pour la r\xE9ussite du but fix\xE9, le retour de Ma\xEBva."), Common::String("PROTHESE"));
	_r07LookLingerie.init(30, Common::String("Un ensemble en dentelle. $En connaisseur, vous notez imm\xE9""diatement que le soutien-gorge est un 95 B."), Common::String("VETEMENT"));
	_r07LookBottle.init(30, Common::String("Il s'agit d'un gel gras lubrifiant."), Common::String("BOUTEILLE"));
	_r07TakeLubricant.init(30, Common::String("Vous venez de prendre un gel gras lubrifiant."), Common::String("GEL LUBRIFIANT"));
	_r07TakeEroticObject.init(30, Common::String("Ces objets familiers peuvent avoir un int\xE9r\xEAt dans votre mission pour retrouver Ma\xEBva."), Common::String("OBJET EROTIQUE"));
	_r07TakeEroticObject_2.init(30, Common::String("Vous imaginez un instant la t\xEAte des policiers qui fouilleraient votre sac en cas de contr\xF4le!"), Common::String("OBJET EROTIQUE"));
	_r07TakeEroticObject_3.init(30, Common::String("Bient\xF4t vous serez \xE0-m\xEAme d'ouvrir une boutique."), Common::String("OBJET EROTIQUE"));
	_r07ExitSecretPassage.init(0, Common::String(""), Common::String("PASSAGE SECRET"));
	_r07LookDoor.init(30, Common::String("Cette porte est condamn\xE9""e."), Common::String("PORTE"));

	// Room 08: library
	_r08InfoVoice.init(60, Common::String("Il vous semble entendre une voix famili\xE8re$il manque ... cet objet ... en haut ..."), Common::String(" "));
	_r08LookPortrait.init(30, Common::String("Il s'agit d'une repr\xE9sentation de Ma\xEBva. L'artiste, pourtant de renom, n'\xE9tait pas en grande forme le jour o\xF9 il a r\xE9""alis\xE9 cette peinture! En utilisant l'escabeau, vous pourriez peut-\xEAtre examiner de plus pr\xE8s l'oeuvre."), Common::String("TABLEAU"));
	_r08LookBust.init(30, Common::String("Ce buste vous semble familier. Il doit \xEAtre identique \xE0 une sculpture r\xE9""cement pr\xE9sent\xE9""e dans un guide mus\xE9ographique. Effectivement, il s'agit bien d'une reproduction d'un buste d'Aphrodite."), Common::String("BUSTE"));
	_r08LookPaintings.init(30, Common::String("Toutes les peintures repr\xE9sentent des sc\xE8nes \xE9rotiques. Plusieurs styles picturaux sont pr\xE9sents."), Common::String("TABLEAU"));
	_r08LookBookcase.init(30, Common::String("Il s'agit d'ouvrages consacr\xE9s \xE0 l'amour sous toutes ses formes."), Common::String("BIBLIOTHEQUE"));
	_r08LookBookcase_2.init(30, Common::String("De nombreux ouvrages \xE9sot\xE9riques garnissent les rayons. Beaucoup sont consacr\xE9s aux m\xE9""diums."), Common::String("BIBLIOTHEQUE"));
	_r08LookBook.init(30, Common::String("Ce livre semble en tr\xE8s mauvais \xE9tat car les pages commencent \xE0 en d\xE9passer."), Common::String("LIVRE"));
	_r08LookPage.init(30, Common::String("Tiens, il s'agit d'une page d'un livre de recettes orientales."), Common::String("PAGE"));
	_r08UseOnPage.init(30, Common::String("Jackpot! C'est la page qui manquait. Les ingr\xE9""dients sont tous pr\xE9sents dans la cuisine \xE0 l'exception des graines de Gingembre."), Common::String("PAGE"));
	_r08LookPage_2.init(30, Common::String("La description de la recette est compl\xE8te. Il ne vous reste plus qu'\xE0 mettre vos talents de cuisinier en action pour confectionner ce mets."), Common::String("PAGE"));
	_r08LookStepladder.init(30, Common::String("Il permet d'acc\xE9""der aux ouvrages sur les rayons sup\xE9rieurs de la biblioth\xE8que.$Il a l'air robuste mais...l'avant-derni\xE8re marche est fendue. M\xE9""fiance."), Common::String("ESCABEAU"));
	_r08UseStepladder.init(30, Common::String("Vous d\xE9placez l'escabeau dans la pi\xE8""ce et pr\xE9""f\xE9rez ne pas prendre appui sur la marche douteuse. Vous pouvez ainsi furetez dans tous les recoins des \xE9tag\xE8res ou admirer de plus pr\xE8s le tableau."), Common::String("ESCABEAU"));
	_r08UseStepladder_2.init(30, Common::String("Vous grimpez au sommet de l'escabeau quand, dans un craquement, votre pied se d\xE9robe. Une marche vient de c\xE9""der et vous \xEAtes projet\xE9 en arri\xE8re. Manque de chance, votre nuque heurte le bord de la table. Castl'X a eu raison de vous."), Common::String("ESCABEAU"));
	_r08LookSideboard.init(30, Common::String("Il est ferm\xE9 \xE0 clef."), Common::String("BUFFET"));
	_r08UseOnSideboard.init(30, Common::String("Un clic se fait entendre. Le buffet est d\xE9sormais ouvert."), Common::String("BUFFET"));
	_r08LookSideboard_2.init(30, Common::String("Le buffet contient une bouteille d'essence de T\xE9r\xE9""benthine peu entam\xE9""e que vous r\xE9""cup\xE9rez."), Common::String("BUFFET"));
	_r08LookSideboard_3.init(30, Common::String("Il est vide."), Common::String("BUFFET"));
	_r08LookPainting.init(30, Common::String("Le tableau sur le piedestal est sign\xE9 d'un peintre r\xE9put\xE9. Voil\xE0 pourquoi il b\xE9n\xE9""ficie de cette mise en valeur particuli\xE8re."), Common::String("TABLEAU"));
	_r08LookPainting_2.init(30, Common::String("Le tableau n'a pas chang\xE9 depuis votre examen pr\xE9""c\xE9""dent. Par contre, le tube du lutrin semble creux."), Common::String("TABLEAU"));
	_r08LookLectern.init(30, Common::String("Vous le d\xE9montez et constatez qu'il est creux et qu'un parchemin est roul\xE9 \xE0 l'int\xE9rieur. Vous le retirez d\xE9licatement."), Common::String("LUTRIN"));
	_r08LookLectern_2.init(30, Common::String("Rien \xE0 voir de sp\xE9""cial"), Common::String("LUTRIN"));
	_r08LookPortrait_2.init(30, Common::String("Ce portrait de Ma\xEBva a \xE9t\xE9 r\xE9""alis\xE9 \xE0 la peinture \xE0 l'huile. A la patine, vous estimez qu'il est tr\xE8s r\xE9""cent. Etrange, l'artiste est connu pour avoir arr\xEAt\xE9 ses activit\xE9s depuis une dizaine d'ann\xE9""es."), Common::String("TABLEAU"));
	_r08LookPortrait_3.init(30, Common::String("En v\xE9rifiant la signature, vous effleurez le tableau. La peinture s'attache \xE0 votre peau. Vous grattez un peu et constatez que la couche superficielle s'\xF4te ais\xE9ment. Dessous, vous devinez une autre toile."), Common::String("TABLEAU"));
	_r08LookPortrait_4.init(50, Common::String("Il s'agit d'une oeuvre criante de v\xE9rit\xE9. $Somme toute, la r\xE9putation de l'artiste $est loin d'\xEAtre usurp\xE9""e."), Common::String("TABLEAU"));
	_r08UseOnPortrait.init(30, Common::String("Peu \xE0 peu et en nettoyant le tableau, vous r\xE9v\xE9lez la v\xE9ritable nature de l'oeuvre."), Common::String("TABLEAU"));
	_r08LookBookcase_3.init(30, Common::String("Vous parcourez rapidement les titres des livres quand l'un d'entre eux, vierge de toute mention attire votre attention."), Common::String("BIBLIOTHEQUE"));
	_r08LookNotebook.init(40, Common::String("C'est un carnet personnel avec des notes. Sur la derni\xE8re page, une mention manuscrite soulign\xE9""e au feutre rouge indique : $'Les bijoux seraient d'excellents vecteurs concernant les transes m\xE9""diumniques \xE0 condition d'avoir l'\xE9""clairage ad\xE9quat.'"), Common::String("LIVRE"));
	_r08LookStatuette.init(40, Common::String("Il s'agit d'une copie \xE0 \xE9""chelle r\xE9""duite d'une sculpture antique. Vous notez que les diff\xE9rentes statuettes pr\xE9sentes dans la pi\xE8""ce semblent fixer un livre \xE0 la couverture jaunie pos\xE9 sur la deuxi\xE8me rang\xE9""e du bas."), Common::String("STATUETTE"));
	_r08TakeBust.init(30, Common::String("Pour quoi faire? En plus, vous risquez de l'endommager. En essayant de le soulever pour jauger son poids, vous remarquez une fine strie sur la circonf\xE9rence du cou."), Common::String("TETE DE BUSTE"));
	_r08UseOnBust.init(30, Common::String("En y regardant de plus pr\xE8s vous remarquez une fine strie sur la circonf\xE9rence du cou."), Common::String("TETE DE BUSTE"));
	_r08LookBustHead.init(30, Common::String("Le buste comporte deux morceaux coll\xE9s."), Common::String("TETE"));
	_r08UseBustHead.init(40, Common::String("La t\xEAte pivote et vous entendez $un clic derri\xE8re vous."), Common::String("TETE"));
	_r08LookTrapdoor.init(30, Common::String("Une latte du plancher dispose d'un m\xE9""canisme sophistiqu\xE9 d'ouverture."), Common::String("TRAPPE"));
	_r08UseTrapdoor.init(40, Common::String("Il y a une ampoule halog\xE8ne $\xE0 l'int\xE9rieur et vous la r\xE9""cup\xE9rez."), Common::String("TRAPPE"));
	_r08UseLamp.init(30, Common::String("Votre action ne d\xE9""clenche rien de sp\xE9""cial."), Common::String("LAMPE"));
	_r08UseOnLamp.init(30, Common::String("Les culots correspondent bien. Vous \xE9""changez donc les ampoules. La pi\xE8""ce vous semble tout \xE0 coup diff\xE9rente et pourtant rien n'a chang\xE9."), Common::String("LAMPE"));
	_r08LookLamp.init(30, Common::String("Cette lampe ne marche pas pourtant l'ampoule semble en bon \xE9tat."), Common::String("LAMPE"));
	_r08LookLamp_2.init(30, Common::String("L'ampoule est grill\xE9""e. Il est d\xE9sormais impossible de remettre la lampe en \xE9tat $de marche."), Common::String("LAMPE"));
	_r08UseOnLamp_2.init(30, Common::String("Je revis !$Quelle joie de me retrouver au milieu de mes lectures favorites. Je donnerais cher pour pouvoir encore feuilleter ces livres. Cela ne tient qu'\xE0 toi. Tu es sur la bonne voie."), Common::String("COLLIER"));
	_r08ExitHall.init(0, Common::String(""), Common::String("HALL"));

	// Room 09: Maeva's bedroom
	_r09InfoRoom.init(40, Common::String("Il s'agit de la chambre de Ma\xEBva."), Common::String(" "));
	_r09InfoMaeva.init(30, Common::String("J'adore ce tableau. Comme il me tarde de revenir en ces lieux et de go\xFBter \xE0 tous les plaisirs terrestres. Non seulement, tu m'aides mais en plus j'avoue que tu es tr\xE8s s\xE9""duisant."), Common::String(" "));
	_r09LookBed.init(30, Common::String("Ce grand lit est recouvert d'un drap en velours. Il a l'air confortable ..."), Common::String("LIT"));
	_r09LookWall.init(30, Common::String("De toute \xE9vidence, la diff\xE9rence de teintes vous indique qu'un tableau ou un miroir a longtemps d\xFB \xEAtre suspendu \xE0 cet endroit."), Common::String("MUR"));
	_r09LookUnderBed.init(30, Common::String("Comme dans votre enfance, vous voulez vous assurer qu'aucun fant\xF4me ne se cache sous le lit. Avec un peu de chance, ce pourrait \xEAtre celui de Ma\xEBva. Malheureusement, il n'en est rien. Par contre, vous distinguez un tableau. Il s'agit d'une peinture repr\xE9sentant deux amoureux enlac\xE9s. Quelle id\xE9""e d'avoir cach\xE9 ceci sous le lit."), Common::String("SOUS LE LIT"));
	_r09UseOnWall.init(30, Common::String("Voil\xE0 qui est mieux."), Common::String("MUR"));
	_r09LookPainting.init(30, Common::String("Il s'agit d'une peinture repr\xE9sentant deux amoureux enlac\xE9s."), Common::String("TABLEAU"));
	_r09LookWardrobe.init(30, Common::String("Elle contient des toilettes de soir\xE9""es de la plus stricte \xE0 la plus provocante."), Common::String("PENDERIE"));
	_r09LookSofa.init(30, Common::String("Il est d'\xE9poque et recouvert tout comme le lit d'un sompteux velours."), Common::String("CANAPE"));
	_r09LookCushion.init(30, Common::String("Il est en parfait \xE9tat; \xE0 tel point que vous vous demandez s'il s'agit de celui d'origine qui aurait travers\xE9 les si\xE8""cles avec bonheur."), Common::String("COUSSIN"));
	_r09LookCushion_2.init(40, Common::String("Il est identique \xE0 son jumeau mais par contre une enveloppe \xE9tait dissimul\xE9""e dessous. Vous la r\xE9""cup\xE9rez."), Common::String("COUSSIN"));
	_r09LookCushion_3.init(50, Common::String("Aucune diff\xE9rence avec le coussin de gauche."), Common::String("COUSSIN"));
	_r09LookBedsideTable.init(30, Common::String("Le tiroir contient une parure de valeur que vous vous empressez de prendre."), Common::String("TABLE DE CHEVET"));
	_r09LookBedsideTable_2.init(30, Common::String("C'est une tr\xE8s belle table de chevet d'\xE9poque."), Common::String("TABLE DE CHEVET"));
	_r09LookVase.init(37, Common::String("C'est un vase de tr\xE8s grande valeur. En y regardant de plus pr\xE8s, $vous apercevez un chiffon $au fond du vase, vous le r\xE9""cup\xE9rez."), Common::String("VASE"));
	_r09LookVase_2.init(30, Common::String("Ce vase est d\xE9sormais vide."), Common::String("VASE"));
	_r09LookVase_3.init(40, Common::String("Contrairement \xE0 celui pos\xE9 sur la penderie, celui-ci n'est qu'une reproduction industrielle."), Common::String("VASE"));
	_r09LookEiderdown.init(30, Common::String("L'edredon favori de Ma\xEBva."), Common::String("EDREDON"));
	_r09LookWindow.init(30, Common::String("Vous n'y voyez gu\xE8re dehors car il fait trop noir."), Common::String("FENETRE"));
	_r09ExitHall.init(0, Common::String(""), Common::String("HALL"));

	// Room 10: bathroom
	_r10InfoMasonry.init(30, Common::String("Vous notez que des travaux importants de ma\xE7onnerie y ont \xE9t\xE9 effectu\xE9s r\xE9""cemment."), Common::String(" "));
	_r10LookBath.init(30, Common::String("Elle est pleine et l'eau semble \xE0 la temp\xE9rature id\xE9""ale pour prendre un bain. De plus, elle est agit\xE9""e de remous. En effet, de petits tuyaux injectent et pompent de l'eau causant cette agitation."), Common::String("BAIGNOIRE"));
	_r10LookTowel.init(25, Common::String("Cette serviette de bain porte l'initiale M."), Common::String("SERVIETTE"));
	_r10LookTowel_2.init(40, Common::String("C'est une serviette classique."), Common::String("SERVIETTE"));
	_r10TakeTowel.init(30, Common::String("Vous avez pris la serviette de bain de Ma\xEBva."), Common::String("SERVIETTE"));
	_r10LookSponge.init(30, Common::String("Et voil\xE0 une v\xE9ritable $\xE9ponge synth\xE9tique !"), Common::String("EPONGE"));
	_r10TakeSponge.init(30, Common::String("Vous venez de prendre une v\xE9ritable \xE9ponge synth\xE9tique."), Common::String("EPONGE"));
	_r10LookPlant.init(30, Common::String("En voil\xE0 une qui ne doit pas craindre les atmosph\xE8res humides. Elle doit venir d'Amazonie ou d'un site comparable. Une feuille tombe d'ailleurs sur le sol. $Vous la ramassez."), Common::String("PLANTE"));
	_r10LookPlant_2.init(30, Common::String("En voil\xE0 une qui ne doit pas craindre les atmosph\xE8res humides. Elle doit venir d'Amazonie ou d'un site comparable."), Common::String("PLANTE"));
	_r10LookBathSalts.init(30, Common::String("D\xE9lassants et relaxants, ils sont parfum\xE9s \xE0 la lavande et doivent teinter l'eau d'un bleu azur."), Common::String("SELS DE BAINS"));
	_r10TakeBathSalts.init(30, Common::String("Ok, vous venez de prendre des sels de bains."), Common::String("SELS DE BAINS"));
	_r10UseOnBath.init(30, Common::String("L'eau commence \xE0 se colorer en bleu, l'endroit id\xE9""al pour s'y relaxer.$Une agr\xE9""able odeur de lavande s'en d\xE9gage."), Common::String("BAIGNOIRE"));
	_r10UseOnBath_2.init(30, Common::String("Je vois que tu appr\xE9""cies autant que moi ce h\xE2vre de d\xE9lassement Je te demanderais bien de me rejoindre mais pour l'instant cela est impossible."), Common::String("BAIGNOIRE"));
	_r10LookTap.init(30, Common::String("Esth\xE9tique et fonctionnel."), Common::String("ROBINET"));
	_r10LookHatch.init(40, Common::String("Cela ressemble fort \xE0 une trappe. $Pour pouvoir y acc\xE8""der, il faudrait $une \xE9""chelle."), Common::String("TRAPPE"));
	_r10LookHatch_2.init(30, Common::String("La trappe ouverte $donne acc\xE8s au grenier."), Common::String("TRAPPE"));
	_r10ExitAttic.init(30, Common::String("Le grenier est plong\xE9 dans le noir \xE0 l'exception des rais de lumi\xE8res en provenance de la salle de bain. Mais cela n'est pas suffisant pour explorer la pi\xE8""ce. Il doit certainement y avoir moyen d'allumer les plafonniers que vous distinguez dans la p\xE9nombre."), Common::String("TRAPPE"));
	_r10ExitAttic_2.init(30, Common::String("Vous acc\xE9""dez p\xE9niblement au grenier. Un lieu auquel la propri\xE9taire ne semble pas accorder un grand int\xE9r\xEAt puisqu'elle a fait abattre l'escalier qui y menait afin d'agrandir la salle d'eau."), Common::String("TRAPPE"));
	_r10UseOnHatch.init(30, Common::String("Vous grimpez au sommet de l'\xE9""chelle quand, dans un craquement, votre pied se d\xE9robe. Un barreau vient de c\xE9""der et vous \xEAtes projet\xE9 en arri\xE8re. Manque de chance, votre nuque heurte le bord de la baignoire. Castl'X a eu raison de vous."), Common::String("TRAPPE"));
	_r10UseOnHatch_2.init(30, Common::String("...ouvert. A vous de jouer."), Common::String("TRAPPE"));
	_r10ExitHall.init(0, Common::String(""), Common::String("HALL"));
	_r10LookMaeva.init(50, Common::String("C'est bien Ma\xEBva, votre pulpeuse hot\xEAsse."), Common::String("MAEVA"));
	_r10LookPaintings.init(30, Common::String("Des cadres en plastique les prot\xE8gent de l'humidit\xE9. Des motifs paysagers sont repr\xE9sent\xE9s."), Common::String("TABLEAU"));
	_r10LookMirror.init(30, Common::String("Ce miroir ne dissimule rien."), Common::String("MIROIR"));
	_r10LookWashbasin.init(40, Common::String("Son \xE9mail en est parfaitement brillant."), Common::String("LAVABO"));
	_r10LookDuck.init(30, Common::String("Il s'agit d'une poterie en forme de canard."), Common::String("POTERIE"));
	_r10LookStool.init(30, Common::String("Il s'agit d'un tabouret."), Common::String("TABOURET"));
	_r10LookLamp.init(30, Common::String("Cette lampe est \xE9teinte."), Common::String("LAMPE"));
	_r10LookChestOfDrawers.init(30, Common::String("En ouvrant la commode vous apercevez une tenue en soie que vous r\xE9""cup\xE9rez."), Common::String("COMMODE"));

	// Room 11: first guest bedroom
	_r11InfoMaeva.init(30, Common::String("Je ne peux r\xE9sister \xE0 un tel plaisir des sens. Ce parfum me rend folle."), Common::String(" "));
	_r11LookAshtray.init(30, Common::String("Il est en alb\xE2tre."), Common::String("CENDRIER"));
	_r11LookPerfume.init(30, Common::String("En provenance direct d'un grand parfumeur de Paris."), Common::String("PARFUM"));
	_r11TakePerfume.init(50, Common::String("Vous venez de prendre un flacon de parfum."), Common::String("PARFUM"));
	_r11LookLamp.init(40, Common::String("L'ampoule vous intrigue: $elle est presque plate et $recouverte d'une fine $couche m\xE9tallique."), Common::String("LAMPE"));
	_r11TakeLamp.init(30, Common::String("Vous risquez de vous br\xFBler."), Common::String("LAMPE"));
	_r11LookFlowers.init(30, Common::String("Ces fausses fleurs sont tr\xE8s bien imit\xE9""es."), Common::String("FLEURS"));
	_r11LookBed.init(45, Common::String("Le lit a l'air particuli\xE8rement bien rembourr\xE9 mais les ressorts du matelas grincent quelque peu."), Common::String("LIT"));
	_r11LookPhoto.init(30, Common::String("C'est une photo de Ma\xEBva en compagnie d'une de ses amies."), Common::String("PHOTO"));
	_r11UseOnLamp.init(45, Common::String("Vous versez quelques gouttes de parfum sur l'ampoule qui se met aussit\xF4t \xE0 gr\xE9siller mais n'explose pas. $Au contraire, ce sont des vol\xFBtes de brume qui envahissent la pi\xE8""ce en y r\xE9pandant une senteur exquise."), Common::String("LAMPE"));
	_r11ExitHall.init(0, Common::String(""), Common::String("HALL"));
	_r11LookPainting.init(40, Common::String("Tout comme les deux autres, $ce tableau repr\xE9sente des nus."), Common::String("TABLEAU"));
	_r11LookLamp_2.init(30, Common::String("Cette lampe est allum\xE9""e."), Common::String("LAMPE"));
	_r11LookBedsideTable.init(25, Common::String("C'est une table de chevet d'\xE9poque."), Common::String("TABLE DE CHEVET"));
	_r11LookChestOfDrawers.init(30, Common::String("C'est une tr\xE8s jolie commode."), Common::String("COMMODE"));
	_r11LookCushions.init(35, Common::String("Tr\xE8s doux au toucher."), Common::String("COUSSINS"));
	_r11LookMaeva.init(35, Common::String("Il s'agit bien de Ma\xEBva."), Common::String("MAEVA"));

	// Room 12: second guest bedroom
	_r12LookDoor.init(40, Common::String("Cette porte donne acc\xE8s au hall."), Common::String("PORTE"));
	_r12UseDoor.init(30, Common::String("Vous ouvrez l\xE9g\xE8rement la porte mais pas suffisamment $pour sortir de la chambre."), Common::String("PORTE"));
	_r12UseDoor_2.init(30, Common::String("La porte est enfin ouverte; $vous pouvez ressortir de la chambre."), Common::String("PORTE"));
	_r12ExitDoor.init(40, Common::String("La porte n'est pas suffisamment $ouverte pour sortir."), Common::String("PORTE"));
	_r12ExitHall.init(0, Common::String(""), Common::String("PORTE"));
	_r12LookMatchbox.init(30, Common::String("Le reflet du miroir laisse appara\xEEtre une bo\xEEte d'allumettes."), Common::String("BOITE"));
	_r12TakeMatchbox.init(40, Common::String("Au fond de la pi\xE8""ce, $vous ramassez une bo\xEEte d'allumettes."), Common::String("BOITE"));
	_r12LookWardrobe.init(30, Common::String("Un mod\xE8le d'\xE9poque et certainement de valeur."), Common::String("ARMOIRE"));
	_r12UseWardrobe.init(40, Common::String("Vous r\xE9ussissez \xE0 ouvrir l'armoire."), Common::String("POIGNEE ARMOIRE"));
	_r12LookWardrobe_2.init(30, Common::String("De nombreux v\xEAtements sont suspendus dans le c\xF4t\xE9 penderie ou pli\xE9s sur les \xE9tag\xE8res."), Common::String("ARMOIRE"));
	_r12UseOnWardrobe.init(31, Common::String("F\xE9licitations, je l'avais \xE9gar\xE9 et ma gouvernante ne l'avait pas retrouv\xE9. $N'est-ce pas qu'il me va bien."), Common::String("ARMOIRE"));
	_r12LookLamp.init(30, Common::String("Cette lampe est allum\xE9""e."), Common::String("LAMPE"));
	_r12LookWindow.init(30, Common::String("Le bois a gonfl\xE9 et vous ne pourriez l'ouvrir qu'en for\xE7""ant. Autant \xE9viter le vandalisme!"), Common::String("FENETRE"));
	_r12LookDesk.init(30, Common::String("Sur le bureau sont dispos\xE9s des articles de papeterie: carnet, crayons, agraphes, trombones."), Common::String("BUREAU"));
	_r12TakePaperclip.init(30, Common::String("Vous r\xE9""cup\xE9rez un trombone."), Common::String("TROMBONE"));
	_r12LookPaperclip.init(30, Common::String("De nombreux trombones sont dispos\xE9s sur le bureau. Il serait peut-\xEAtre utile d'en r\xE9""cup\xE9rer un!"), Common::String("TROMBONE"));
	_r12LookSeat.init(30, Common::String("Comme le reste du mobilier de cette chambre, c'est un mod\xE8le d'\xE9poque."), Common::String("SIEGE"));

	// Room 13: attic
	_r13LookPainting.init(30, Common::String("Vu l'encombrement de la toile, elle n'a pas du trouver place sur les murs des autres pi\xE8""ces."), Common::String("PEINTURE"));
	_r13LookChest.init(30, Common::String("Il est ferm\xE9 \xE0 cl\xE9."), Common::String("COFFRE"));
	_r13TakeChest.init(30, Common::String("Il est beaucoup trop lourd. Pensez, du ch\xEAne massif. Vous essayez cependant vainement; vous l'avez \xE0 peine d\xE9plac\xE9."), Common::String("COFFRE"));
	_r13UseOnChest.init(40, Common::String("La cl\xE9 convient et le coffre s'ouvre. $Il contient des tas d'album-photos."), Common::String("COFFRE"));
	_r13LookAlbums.init(30, Common::String("La plupart des albums sont consacr\xE9s \xE0 Ma\xEBva et \xE0 la demeure. Les clich\xE9s vous confirment que malgr\xE9 son jeune \xE2ge, la ch\xE2telaine a eu une vie bien remplie et tr\xE8s tumultueuse."), Common::String("ALBUMS"));
	_r13LookAlbums_2.init(30, Common::String("Ces lieux ont souvent \xE9t\xE9 le th\xE9""atre d'orgies propres \xE0 procurer jouissance \xE0 tous les sens des participants. Vous regrettez de n'avoir pu \xEAtre convi\xE9 \xE0 de telles soir\xE9""es. Mais si vous ramenez Ma\xEBva sur terre, qui sait?"), Common::String("ALBUMS"));
	_r13LookAlbums_3.init(30, Common::String("D'ailleurs, cette pens\xE9""e vous tire de la contemplation des photographies. Cela ne vous avance gu\xE8re."), Common::String("ALBUMS"));
	_r13LookAlbums_4.init(30, Common::String("Il y a tellement de documents et vous ne savez m\xEAme pas quoi chercher."), Common::String("ALBUMS"));
	_r13UseOnAlbums.init(30, Common::String("Il existe des photos d'\xE0-peu-pr\xE8s toutes les pi\xE8""ces du ch\xE2teau. Vous essayez de retrouver celles les plus repr\xE9sentatives de chaque pi\xE8""ce."), Common::String("PHOTO"));
	_r13InfoPhotoDetail.init(30, Common::String("Ca y est, un d\xE9tail sur cette photo vous saute aux yeux."), Common::String("PHOTO"));
	_r13UseChest.init(33, Common::String("En bougeant le coffre, vous avez remarqu\xE9 qu'un bout de papier \xE9tait gliss\xE9 dessous. Heureusement le fond du coffre n'est pas plat et vous arrivez \xE0 extirper le document."), Common::String("COFFRE"));
	_r13LookArmours.init(30, Common::String("Elles sont v\xE9ritables et en tr\xE8s bon \xE9tat. Elles sont parfaitement polies sauf celle de droite \xE0 l'emplacement de la jupe."), Common::String("ARMURES"));
	_r13UseOnArmours.init(30, Common::String("D'une fa\xE7on ou une autre, Ma\xEBva ne peut r\xE9sister $\xE0 une telle vision."), Common::String("ARMURES"));
	_r13LookBeams.init(30, Common::String("Les poutres traversi\xE8res font bien dans les 10m. Il vous parait impossible d'acc\xE9""der aux combles."), Common::String("POUTRES"));
	_r13LookHelm.init(30, Common::String("La visi\xE8re est rabattable."), Common::String("HEAUME"));
	_r13UseHelm.init(30, Common::String("Vous trouvez une cl\xE9 fix\xE9""e par un morceau de sparadrap sur l'int\xE9rieur du heaume."), Common::String("HEAUME"));
	_r13ExitHatch.init(0, Common::String(""), Common::String("TRAPPE"));
	_r13LookWindow.init(30, Common::String("Impossible de voir \xE0 travers les vitres, elles sont trop sales."), Common::String("FENETRE"));
	_r13LookCeilingLight.init(30, Common::String("C'est un tr\xE8s vieux plafonnier."), Common::String("PLAFONNIER"));
	_r13LookTrunk.init(30, Common::String("La malle est tout aussi vieille que le reste des objets de ce grenier."), Common::String("MALLE"));
	_r13LookCases.init(40, Common::String("Ces 2 malettes ne semblent pas vides. En effet elles contiennent chacune deux pistolets. Si ceux de la premi\xE8re malette ne contiennent pas de poudre, les armes de la seconde sont charg\xE9""es."), Common::String("MALLETTE"));
	_r13TakePistols.init(30, Common::String("Vous venez de r\xE9""cup\xE9rer de vieux pistolets de collection."), Common::String("MALLETTE"));
}

} // End of namespace Castlx

# Each gun as this folder's tools take it: (the mod's name for the file, its animation package, the clips, the meshes: [folder of gamesounds --mesh]).
# clips: part-used and empty, "name:which" where the package has two of one name (the ordinary magazine's and the long one's, told apart by where the
# hand holds them: the long one lower; the PP-2000's partial pair is in the file the other way round). The M82A3's two BoltActions are another gun's
# leftovers (it loads itself): left out. ARMS: the draws of the player's arms every recording gets (the Marines' and Dima's, one skeleton).
F, E = 'ReloadClipFull', 'ReloadClipEmpty'
GUNS = {
    # the missing guns
    'PP2000':  dict(pack='pp2000', partial=F + ':1', empty=E + ':0', mesh=['pp2000', 'pp2000_mag']),
    'PP2000X': dict(pack='pp2000', partial=F + ':0', empty=E + ':1', mesh=['pp2000', 'pp2000_mag_extended']),
    'MP443':   dict(pack='mp443grach', partial='ReloadFull', empty='ReloadEmpty', mesh=['mp443']),
    'M9':      dict(pack='m9', partial='ReloadFull', empty='ReloadEmpty', mesh=['m9']),
    'M27':     dict(pack='m416_lmg', partial=F, empty=E, mesh=['m27iar']),
    'M39':     dict(pack='m39ebr', partial=F, empty=E, mesh=['m39ebr']),
    'SVD':     dict(pack='svddragunov', partial=F, empty=E, mesh=['svd']),
    'SKS':     dict(pack='sks', partial=F, empty=E, mesh=['sks']),
    'PDWR':    dict(pack='magpulpdr', partial=F + ':0', empty=E + ':0', mesh=['magpulpdr', 'magpulpdr_regularmag']),
    'PDWRX':   dict(pack='magpulpdr', partial=F + ':1', empty=E + ':1', mesh=['magpulpdr', 'magpulpdr_extendedmag']),
    'USAS12':  dict(pack='usas_12', partial=F + ':0', empty=E + ':0', mesh=['usas-12', 'usas_12_regularmag', 'usas_12_ironsight']),
    'USAS12X': dict(pack='usas_12', partial=F + ':1', empty=E + ':1', mesh=['usas-12', 'usas_12_extendedmag', 'usas_12_ironsight']),
    'DAO12':   dict(pack='dao12', partial='Reload', empty='Reload', mesh=['dao-12']),
    'M60':     dict(pack='m60', partial='Reload', empty='Reload', mesh=['m60', 'm60_sight', 'm60_bipods']),
    'TYPE88':  dict(pack='type_88', partial='Reload', empty='Reload', mesh=['type88', 'type88_ironsight', 'type_88_bipod']),
    'M82A3':   dict(pack='m82a3', partial=E + ':1', empty=E + ':0', mesh=['m82a3', 'm82a3_bipod']),
    'M40A5':   dict(pack='m40a5', partial=E + ':0', empty=E + ':1', bolt='BoltAction', mesh=['m40a5']),
    'SV98':    dict(pack='sv98', partial='reloadClipFull', empty='reloadClipEmpty', bolt='BoltAction:0', mesh=['sv98', 'sv98_bipods']),
    'M98B':    dict(pack='model98b', partial=E + ':1', empty=E + ':0', bolt='BoltAction:1', mesh=['model_98b']),
    # those recorded in the game: the proof, and their clips for whoever wants them
    'MP7':     dict(pack='mp7', partial=F + ':0', empty=E + ':0', mesh=['mp7', 'mp7_regularmag']),
    'MP7X':    dict(pack='mp7', partial=F + ':1', empty=E + ':1', mesh=['mp7', 'mp7_extendedmag']),
    'F2000':   dict(pack='f2000', partial=F, empty=E, mesh=['f2000']),
    'P90':     dict(pack='p90', partial=F, empty=E, mesh=['p90']),
    'ASVAL':   dict(pack='asval', partial=F, empty=E, mesh=['asval']),
    'M240':    dict(pack='m240', partial='Reload', empty='Reload', mesh=['m240']),
    'SCARH':   dict(pack='scar_h', partial=F, empty=E, mesh=['scar-h']),
    'AK74M':   dict(pack='ak74', partial=F, empty=E, mesh=['ak74']),
    'AEK971':  dict(pack='aek971', partial=F, empty=E, mesh=['aek971']),
}
GLOVES, FOREARMS, SLEEVES = (13755, 15051), (2016, 13035), (8529, 0)
ARMS = {
    GLOVES: [49, 50, 74, 65, 48, 47, 52, 53, 67, 68, 60, 58, 57, 63, 62, 70, 64, 73, 72, 69, 59, 54, 55, 125, 140, 126, 141, 131, 130, 136, 135, 143, 123,
             138, 137, 145, 146, 122, 142, 147, 133, 132, 127, 128, 121],
    FOREARMS: [47, 45, 48, 77, 49, 65, 46, 74, 50, 72, 120, 118, 121, 150, 122, 58, 119, 123],
    SLEEVES: [6, 45, 46, 44, 47, 48, 77, 9, 117, 118, 120, 121, 119, 150],
}
DIMA = {
    (9684, 6759): [49, 48, 74, 65, 50, 47, 72, 122, 121, 58, 123, 120, 145, 68, 67, 53, 52, 63, 57, 62, 73, 60, 59, 64, 54, 69, 70, 140, 141, 126, 125, 131,
                   130, 136, 135, 146, 132, 137, 127, 147, 142, 138],
    (4890, 16443): [55, 58, 74, 65, 54, 53, 70, 69, 68, 73, 60, 59, 64, 63, 49, 128, 127, 126, 143, 142, 141, 146, 147, 132, 131, 133, 137, 136, 138],
}

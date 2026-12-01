// Extended-visibility exclusions in the converted arcade node numbering.
// stage, object, PC node (FFFF: an additional exclusion), arcade node.
// LASV: sphere/geometry counterparts verified with the owned PC and arcade data.
{18,1,31,30},
{18,3,78,80},
{18,3,80,82},
// The arcade's billboard facade added by distant section lists; keep its own section.
{18,3,0xffff,4},
// MAYA: the seven excluded wall/terrain nodes move by four in the arcade tree.
// Exact world-space bounds match the owned PC nodes; their own sections remain visible.
{25,2,696,700},
{25,2,697,701},
{25,2,699,703},
{25,2,700,704},
{25,2,702,706},
{25,2,729,733},
{25,2,731,735},
// EAST: the rear ridge mesh shifts by two nodes in the cabinet tree.
{29,1,60,62},
// METR: cabinet impostors 4/5 are authored in sections 0..98; the 3D
// tower (2) starts at 101. Never union either representation into the other's
// sections. Preserve actual current-section uses, including later return views.
{11,7,0xffff,2},
{11,7,0xffff,4},
{11,7,0xffff,5},

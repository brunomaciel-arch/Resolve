/*
===========================================================================
RESOLVE 1.3.4 — textos da administração do servidor

RS_ADM( código, português, inglês ). O servidor manda o código e os nomes; cada
jogador lê no idioma dele, e o console do servidor no idioma de rs_lang.

  %1 a %4   o texto que veio junto
  %d2       o mesmo, como duração: segundos viram "10 min", "2 h"; 0 = sem prazo
  %l2       o mesmo, como nível: 1 moderador, 2 admin, 3 dono
  {3 ...}   só aparece se o texto 3 veio
===========================================================================
*/

// RESOLVE: sem include guard de propósito

// contas
RS_ADM( "in",			"Você entrou como %l1: %2.",										"You are signed in as %l1: %2." )
RS_ADM( "out",			"Você saiu da conta.",												"You signed out." )
RS_ADM( "badlogin",		"Nome ou senha errados.",											"Wrong name or password." )
RS_ADM( "locked",		"Muitas tentativas. Espere %d1.",									"Too many tries. Wait %d1." )
RS_ADM( "badcode",		"Código errado, usado ou vencido. Peça outro a um dono, ou digite na janela do servidor: rs_admin code owner",									"Wrong, used or expired code. Ask an owner for another, or type in the server window: rs_admin code owner" )
RS_ADM( "badname",		"Nome de conta: 2 a 20 letras, números, - ou _.",					"Account name: 2 to 20 letters, digits, - or _." )
RS_ADM( "taken",		"Já existe uma conta com esse nome.",								"There is already an account with that name." )
RS_ADM( "shortpass",	"A senha precisa de 6 letras ou mais.",								"The password needs 6 or more characters." )
RS_ADM( "created",		"Conta %2 criada. Você é %l1 deste servidor.",						"Account %2 created. You are %l1 of this server." )
RS_ADM( "newpass",		"Senha trocada.",													"Password changed." )
RS_ADM( "full",			"Não cabem mais contas.",											"No room for more accounts." )
RS_ADM( "invited",		"%2^7 convidou você para ser %l1 deste servidor. Crie sua conta em F7, Servidor.",
																							"%2^7 invited you to be %l1 of this server. Create your account in F7, Server." )
RS_ADM( "invsent",		"Convite de %l1 enviado a %2^7.",									"Sent %2^7 an invite to be %l1." )
RS_ADM( "code",			"Código de %l1: %2  (vale uma vez; prazo: %d3)",					"Code for %l1: %2  (works once; time limit: %d3)" )
RS_ADM( "resetcode",	"Código para %1 criar outra senha: %2  (vale uma vez; prazo: %d3)",		"Code for %1 to set a new password: %2  (works once; time limit: %d3)" )
RS_ADM( "ownercode",	"Este servidor ainda não tem dono. No jogo: Esc, Servidor, Minha conta (ou /rs_code %1 conta senha). Código: %1",
																							"This server has no owner yet. In the game: Esc, Server, My account (or /rs_code %1 account password). Code: %1" )
RS_ADM( "acclevel",		"%1 agora é %l2.",													"%1 is now %l2." )
RS_ADM( "accgone",		"A conta %1 foi removida.",											"The account %1 was removed." )
RS_ADM( "revoked",		"Convites e códigos cancelados: %1.",								"Invites and codes canceled: %1." )
RS_ADM( "yougone",		"A sua conta neste servidor foi removida.",							"Your account on this server was removed." )
RS_ADM( "youlevel",		"Agora você é %l1 deste servidor.",									"You are now %l1 of this server." )
RS_ADM( "lastowner",	"O servidor precisa de pelo menos um dono.",						"The server needs at least one owner." )
RS_ADM( "noacc",		"Não existe conta com o nome %1.",									"There is no account named %1." )
RS_ADM( "acc",			"  %1  %l2",														"  %1  %l2" )

// respostas
RS_ADM( "nolevel",		"Só para %l1 ou acima. Entre na sua conta em F7, Servidor.",			"Only for %l1 or above. Sign in under F7, Server." )
RS_ADM( "onlyowner",		"Só o dono do servidor pode fazer isso.",								"Only the owner of the server can do that." )
RS_ADM( "higher",		"%1^7 tem o mesmo nível que você, ou mais.",							"%1^7 has your level or a higher one." )
RS_ADM( "noplayer",		"Ninguém com o nome ou número %1.",									"Nobody with the name or number %1." )
RS_ADM( "many",			"Mais de um jogador com %1 no nome. Use o número.",					"More than one player with %1 in the name. Use the number." )
RS_ADM( "usage",		"Uso: rs_admin %1",													"Usage: rs_admin %1" )
RS_ADM( "nocmd",		"Não existe o comando %1. Digite rs_admin para ver a lista.",		"There is no command %1. Type rs_admin for the list." )
RS_ADM( "nomap",		"O servidor não tem o mapa %1.",										"The server does not have the map %1." )
RS_ADM( "nomode",		"Modo de jogo desconhecido: %1.",									"Unknown game mode: %1." )
RS_ADM( "norule",		"Não existe a regra %1.",											"There is no rule %1." )
RS_ADM( "badvalue",		"Valor inválido: %1.",												"Invalid value: %1." )
RS_ADM( "notplaying",	"%1^7 não está jogando.",											"%1^7 is not playing." )
RS_ADM( "yourself",		"Você precisa estar jogando.",										"You have to be playing." )
RS_ADM( "noroom",		"Não há espaço ao lado de %1^7.",									"There is no room next to %1^7." )
RS_ADM( "noduel",		"%1^7 não está em duelo.",											"%1^7 is not in a duel." )
RS_ADM( "nopun",		"Nada para retirar de %1^7.",										"%1^7 has nothing to lift." )
RS_ADM( "local",		"%1^7 é quem hospeda a partida.",									"%1^7 is hosting this game." )
RS_ADM( "novote",		"Nenhuma votação aberta.",											"There is no vote open." )
RS_ADM( "norot",		"A rotação está vazia. Preencha rs_rotation.txt.",					"The rotation is empty. Fill in rs_rotation.txt." )
RS_ADM( "hidden",		"O dono deste servidor não mostra as regras dele.",					"The owner of this server keeps its rules hidden." )
RS_ADM( "saved",		"%1 = %2",															"%1 = %2" )

// o que aconteceu (para todos)
RS_ADM( "kick",			"%1^7 foi expulso por %2^7{3 . Motivo: %3}",							"%1^7 was kicked by %2^7{3 . Reason: %3}" )
RS_ADM( "ban",			"%1^7 foi banido por %2^7, %d3{4 . Motivo: %4}",						"%1^7 was banned by %2^7, %d3{4 . Reason: %4}" )
RS_ADM( "mute",			"%1^7 foi silenciado por %2^7, %d3{4 . Motivo: %4}",					"%1^7 was muted by %2^7, %d3{4 . Reason: %4}" )
RS_ADM( "freeze",		"%1^7 foi congelado por %2^7, %d3{4 . Motivo: %4}",					"%1^7 was frozen by %2^7, %d3{4 . Reason: %4}" )
RS_ADM( "duelban",		"%1^7 não pode duelar, %d3, por decisão de %2^7{4 . Motivo: %4}",		"%1^7 cannot duel, %d3, by decision of %2^7{4 . Reason: %4}" )
RS_ADM( "unban",		"O banimento de %1^7 foi retirado por %2^7.",							"%2^7 lifted the ban on %1^7." )
RS_ADM( "unmute",		"%1^7 pode falar de novo.",											"%1^7 can talk again." )
RS_ADM( "unfreeze",		"%1^7 foi descongelado.",											"%1^7 is no longer frozen." )
RS_ADM( "unduelban",	"%1^7 pode duelar de novo.",										"%1^7 can duel again." )
RS_ADM( "spec",			"%1^7 foi para espectador, por %2^7.",								"%2^7 moved %1^7 to spectator." )
RS_ADM( "team",			"%2^7 mudou a equipe de %1^7.",										"%2^7 changed %1^7's team." )
RS_ADM( "slap",			"%1^7 levou um tapa de %2^7.",										"%1^7 was slapped by %2^7." )
RS_ADM( "endduel",		"O duelo de %1^7 foi encerrado por %2^7.",							"%2^7 ended %1^7's duel." )
RS_ADM( "map",			"%2^7 trocou o mapa: %1",											"%2^7 changed the map: %1" )
RS_ADM( "restart",		"%1^7 reiniciou o mapa.",											"%1^7 restarted the map." )
RS_ADM( "vetoed",		"%1^7 cancelou a votação.",											"%1^7 canceled the vote." )
RS_ADM( "voteson",		"Votações liberadas.",												"Votes are allowed." )
RS_ADM( "votesoff",		"Votações desligadas.",												"Votes are off." )
RS_ADM( "infoon",		"As regras deste servidor estão à mostra: F7 ou /rs_info.",			"The rules of this server are now visible: F7 or /rs_info." )
RS_ADM( "infooff",		"As regras deste servidor não estão mais à mostra.",					"The rules of this server are no longer visible." )
RS_ADM( "preset",		"%2^7 aplicou o preset de regras %1.",								"%2^7 applied the rule preset %1." )
RS_ADM( "toarena",		"%2^7 levou %1^7 para a Arena.",										"%2^7 moved %1^7 to the Arena." )
RS_ADM( "tomain",		"%2^7 levou %1^7 para a Principal.",									"%2^7 moved %1^7 to Main." )
RS_ADM( "noarena",		"Não há Arena agora: ela existe no FFA e no Team FFA, com rs_arena 1.",	"There is no Arena right now: it exists in FFA and Team FFA, with rs_arena 1." )
RS_ADM( "godon",		"Você está invencível: nenhum golpe tira vida. Em duelo, não vale.",	"You are invincible: no hit takes health. It does not count in duels." )
RS_ADM( "godoff",		"Você não está mais invencível.",									"You are no longer invincible." )
RS_ADM( "vanishon",		"Você está invisível: só quem administra vê você. Atravessa todos, e nada acerta você.",
																							"You are invisible: only the staff sees you. You pass through everyone, and nothing hits you." )
RS_ADM( "vanishoff",	"Todos veem você de novo.",											"Everyone sees you again." )
RS_ADM( "vanishduel",	"Invisível, você não desafia nem aceita duelos. /rs_admin vanish para voltar.",	"While invisible you can neither challenge nor accept duels. /rs_admin vanish to come back." )
RS_ADM( "novanish",		"Agora não: saia do duelo ou do veículo, ou largue a bandeira.",		"Not now: leave the duel or vehicle, or drop the flag." )
RS_ADM( "idle",			"%1^7 foi para espectador: %d2 sem jogar.",							"%1^7 moved to spectator: %d2 without playing." )
RS_ADM( "next",			"Próximo mapa: %1",													"Next map: %1" )

// só para a pessoa
RS_ADM( "youmute",		"Você está sem falar, %d1{2 . Motivo: %2}",							"You are muted, %d1{2 . Reason: %2}" )
RS_ADM( "youfreeze",	"Você foi congelado, %d1{2 . Motivo: %2}",							"You are frozen, %d1{2 . Reason: %2}" )
RS_ADM( "youduelban",	"Você não pode duelar aqui, %d1{2 . Motivo: %2}",						"You cannot duel here, %d1{2 . Reason: %2}" )
RS_ADM( "heduelban",	"%1^7 não pode duelar neste servidor agora.",							"%1^7 cannot duel on this server right now." )
RS_ADM( "spam",			"Devagar no chat: espere %d1.",										"Slow down the chat: wait %d1." )
RS_ADM( "needmod",		"Este servidor usa o Resolve %1: sem o mod, não dá para ficar. github.com/brunomaciel-arch/Resolve",
																							"This server runs Resolve %1: you cannot stay without the mod. github.com/brunomaciel-arch/Resolve" )
RS_ADM( "nomod",		"Este servidor usa o Resolve %1. Sem essa versão, só dá para assistir. github.com/brunomaciel-arch/Resolve",
																							"This server runs Resolve %1. Without that version you can only watch. github.com/brunomaciel-arch/Resolve" )
RS_ADM( "goto",			"Você está ao lado de %1^7.",										"You are next to %1^7." )
RS_ADM( "brought",		"%1^7 trouxe você.",													"%1^7 brought you over." )
RS_ADM( "ignore",		"Bloqueado só para você: %1^7. Nada de chat nem de desafios.",		"Blocked just for you: %1^7. No chat and no challenges." )
RS_ADM( "unignore",		"%1^7 não está mais bloqueado para você.",							"%1^7 is no longer blocked for you." )
RS_ADM( "ignself",		"Não dá para bloquear a si mesmo.",									"You cannot block yourself." )
RS_ADM( "reported",		"Denúncia enviada. Obrigado.",										"Report sent. Thank you." )
RS_ADM( "repwait",		"Espere %d1 para denunciar de novo.",								"Wait %d1 to report again." )
RS_ADM( "repoff",		"As denúncias estão desligadas neste servidor.",						"Reports are off on this server." )
RS_ADM( "repuse",		"Uso: /rs_report <jogador> <motivo>",								"Usage: /rs_report <player> <reason>" )

// só para quem administra
RS_ADM( "report",		"DENÚNCIA de %1^7 contra %2^7: %3",									"REPORT from %1^7 about %2^7: %3" )
RS_ADM( "gone",			"%1^7 saiu com uma punição ativa.",									"%1^7 left while under a penalty." )
RS_ADM( "rejected",		"%1^7 tentou entrar, mas está banido.",								"%1^7 tried to join while banned." )

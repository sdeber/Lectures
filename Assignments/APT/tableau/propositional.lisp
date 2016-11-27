(defun parse (stream)
  (do ((symbol (read-char stream nil nil)
	       (read-char stream nil nil))
       (lst '())
       (tmp '()))
      ((null symbol) (if (null tmp)
			 lst
			 (append lst (list tmp))))
    (cond
      ((char= symbol #\space) nil)
      ((char= symbol #\newline)
       (if (not (null tmp))
	   (progn (setf lst (append lst (list tmp)))
		  (setf tmp '()))))
      ((alpha-char-p symbol)
       (setf tmp (append tmp (list (char-int symbol)))))
      ((char= symbol #\~)
       (setf tmp (append tmp (list (- (char-int (read-char stream)))))))
      (t "error"))))

(defun search-contradiction (symbol path)
  (if (or (= symbol 0) (member (- symbol) path))
      t
      nil))

;;check-closed function searches the tree in depth first order if
;;the path can not be closed, otherwise it proceeds in a breath first
;;order. It exits as long as a open path is encountered.
(defun check-closed (path formula-list)
  (if (null formula-list)
      path ;;no proof,return the path that can not be closed.
      (loop with result = nil
	 for symbol in (car formula-list)
	 do (setf result
		  (if (search-contradiction symbol path)
		      ;;find a contradition, branch closed.
		      nil
		      ;;no contradition found, expanding the tree
		      (check-closed (cons symbol path) (cdr formula-list))))
	 finally (return result))))

(defun tableau (formula-list)
  (loop for symbol in (car formula-list)
       collect (check-closed (list symbol) (cdr formula-list))))

(defun select-branch (tableau)
  (car tableau))

(defun generate-applicable-formula-list (branch formula-list test-func)
  (loop for formula in formula-list
       when (funcall test-func branch formula)
       collect formula))

(defun apply-extension-rule (branch formula tableau)
  (loop for literal in formula
       collect (nconc (list literal) branch) into result
       finally (return (append result tableau))))

(defun check-closure (branch)
  (if (null branch)
      nil
      (if (search-contradiction (car branch) (cdr branch))
	  t
	  (check-closure (cdr branch)))))

(defun dfs-propositional (current-tableau depth depth-limit test-func formula-list)
  (cond
    ((null current-tableau) t)
    ((> depth depth-limit) nil)
    (t (let* ((current-branch (select-branch current-tableau))
	      (applicable-formula-list (generate-applicable-formula-list
					current-branch
					formula-list
					test-func)))
	 (if (check-closure current-branch)
	     (dfs-propositional (cdr current-tableau)
				depth
				depth-limit
				test-func
				formula-list)
	     (if (null applicable-formula-list)
		 nil
		 (loop for formula in applicable-formula-list
		      do (if (dfs-propositional
			      (apply-extension-rule current-branch
						    formula
						    (cdr current-tableau))
			      (1+ depth)
			      depth-limit
			      test-func
			      formula-list)
			     (return-from dfs-propositional t)
			     nil)
		      finally (return nil))))))))

(defun connection (branch formula)
  (let ((leaf (car branch)))
    (loop for literal in formula
       do (if (or (= (- leaf) literal) (= leaf 1000))
	      (return t))
       finally (return nil))))

(defun weak-connection (branch formula)
  (loop for literal in formula
     do (if (search-contradiction literal branch)
	    (return t))
     finally (return nil)))

(defun regularity (branch formula)
  (loop for literal in formula
       do (if (member literal branch)
	      (return-from regularity nil))
       finally (return t)))

(defun initialize (formula)
  (let ((root (list 1000)))
    (loop for literal in formula
       collect (nconc (list literal) root))))

(defun foldup (branch closed-mark-list)
  (let* ((leaf (caar branch))
	 (length (list-length branch))
	 (foldup-position (loop for mark in closed-mark-list
			     minimize (loop for (literal edge) in branch
					   and pos = 0 then (1+ pos)
					   do (if (and (= literal leaf)
						       (/=  pos 0))
						      (return pos))
					   finally (return (1- length)))))
	 (element (nth foldup-position branch)))
	(setf (nth foldup-position branch)
	      (list (car element)
		    (cons (- leaf) (cadr element))))
	branch))
    
;;position is calculated from the root to the node
;;position = total length - index number.
;;literal should be folded up to the predecessor of the
;;marked node.
(defun check-closure-extended (literal branch)
  (loop 
     for (element edge) in branch
     do  (if (or (= element (- literal))
		 (search-contradiction literal edge))
	     (return element))
     finally (return nil)))

;;((close-branch-marklist) foldedup-branch)
(defun dfs (branch formula formula-list)
  (if (null formula)
      (list nil branch)
      (let* ((current-literal (car formula))
	     (mark (check-closure-extended current-literal branch)))
	(if (not (null mark))
	    (let ((result (dfs branch (cdr formula) formula-list)))
	      (if (null result)
		  nil
		  (list (push mark (car result))
			(foldup (cadr result) (car result)))))
	    ;;extension rule applied, incresing the depth count
	    (let ((applicable-formula-list (generate-applicable-formula-list
					    (list current-literal)
					    formula-list
					    #'connection)))
	      (if (null applicable-formula-list)
		  nil
		  (loop for f in applicable-formula-list
		     do (let ((result (dfs (cons (list current-literal nil) branch)
					   f
					   formula-list)))
			  (if (not (null result))
			      (let ((restpart (dfs (cdr (cadr result)) (cdr formula)
						   formula-list)))
				(if (null restpart)
				    ;;failed
				    (return  nil)
				    (return (list (append (car restpart)
							  (car result))
						  (foldup (cadr restpart)
							  (append (car restpart)
								  (car result)))))))))
		     finally (return  nil))))))))


(defun proof (filename heuristics)
  (let* ((file (open filename))
	 (formula-list (parse file)))
    (close file)
    (dfs-iterative-deepening formula-list heuristics)))

(defun proof-with-foldup (filename)
  (let* ((file (open filename))
	 (formula-list (parse file)))
    (close file)
    (loop for formula in formula-list
	 do (if (dfs (list (list 1000 nil)) formula formula-list)
		(return t))
	 finally (return nil))))


(defun dfs-iterative-deepening (formula-list heuristics)
  (loop for depth-limit = 1 then (1+ depth-limit)
     do (progn (format t "Current depth limit: ~A~%" depth-limit)
	       (loop for formula in formula-list
		  do (if (dfs-propositional (initialize formula)
					    1
					    depth-limit
					    heuristics
					    formula-list)
			 (return-from dfs-iterative-deepening t))))))

(defun Brute-force (filename)
  (let* ((file (open filename))
	 (formula-list (parse file)))
    (close file)
    (tableau formula-list)))